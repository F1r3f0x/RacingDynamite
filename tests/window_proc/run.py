"""Replay Game_WindowProc and verify its real Win32 callback dispatch."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))

from build_link_host import verified_host
from contract import CALLBACK, Callback, compare
from lisa_port_contract import compiler_environment, digest, mutate_statement, read
from matching_build import toolchain, windows_path
from matching_core import Coff
from port_behavior import CONTRACTS, build_contract_owner, owner_evidence
from port_leaf_contract import compile_control, logged
from vendor_runtime import rename_imports

CONTRACT = 'window-proc-v1'
OWNER = 'decomp/src/platform.c'


def authenticated(report, path):
    data = path.read_bytes()
    if digest(data) != report['artifact_hashes'][str(path)]:
        raise ValueError('Changed production artifact: ' + path.name)
    return data


def native(output, report, variants, compiler, env):
    support = Path(report['image']).parent
    arguments = json.loads(authenticated(report, support / 'arguments.json'))
    inputs = [arg for arg in arguments
              if not arg.startswith('/') and arg.lower().endswith(('.obj', '.lib'))]
    merges = [arg for arg in arguments if arg.startswith('/MERGE:')]
    platform = Path(OWNER).with_suffix('.obj').name
    if platform not in inputs or any(Path(arg).name != arg for arg in inputs):
        raise ValueError('Expected local production link inputs including the complete platform owner')
    host, _ = verified_host(ROOT, compiler)
    source = Path(__file__).with_name('caller.c')
    driver = output / 'driver.obj'
    command = ['wine', str(compiler / 'bin/CL.EXE'), '/nologo', '/c', '/TC', '/O2', '/Gy',
               '/I' + windows_path(ROOT / 'decomp/include'), '/Fo' + windows_path(driver), windows_path(source)]
    logged(command, output / 'driver-compiler.log', env)
    (output / 'driver.json').write_text(json.dumps(dict(command=command,
        source_sha256=digest(source.read_bytes()), object_sha256=digest(driver.read_bytes())), indent=2) + '\n')
    driver_coff = Coff(driver.read_bytes())

    results = {}
    for role, raw_object in variants.items():
        directory = output / role
        directory.mkdir()
        owner_coff = Coff(raw_object)
        bound, _ = rename_imports(raw_object)
        if Coff(bound).function(CALLBACK) != owner_coff.function(CALLBACK):
            raise ValueError('Preparing the native link changed the tested callback')
        with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as temp:
            scratch = Path(temp)
            for name in inputs:
                data = bound if name == platform else authenticated(report, support / name)
                (scratch / name).write_bytes(data)
            shutil.copyfile(driver, scratch / 'driver.obj')
            args = ['/NOLOGO', '/ENTRY:mainCRTStartup', '/SUBSYSTEM:CONSOLE', '/MACHINE:I386',
                    '/OPT:REF', '/INCREMENTAL:NO', '/OUT:smoke.exe', '/MAP:smoke.map',
                    *merges, 'driver.obj', *inputs]
            (scratch / 'smoke.rsp').write_text(''.join(f'"{arg}"\n' for arg in args), encoding='cp1252')
            try:
                logged([str(host), str(compiler / 'bin/LINK.EXE'), '@smoke.rsp'], scratch / 'link.log', env)
            finally:
                for name in ('smoke.rsp', 'link.log', 'smoke.exe', 'smoke.map'):
                    if (scratch / name).is_file():
                        shutil.copyfile(scratch / name, directory / name)
        image, map_path = directory / 'smoke.exe', directory / 'smoke.map'
        callback = Callback.linked(image, map_path)
        body = callback.verify_body(owner_coff)
        registration = callback.linked_pointer(map_path, driver_coff, '_main')
        outcome = subprocess.run(['wine', str(image)], cwd=directory, env=env,
                                 capture_output=True, timeout=60)
        (directory / 'run.log').write_bytes(outcome.stdout + outcome.stderr)
        results[role] = dict(exit_code=outcome.returncode, image_sha256=digest(image.read_bytes()),
                             registration_pointer_rva=registration, **body)
    return results


def run():
    if not __debug__:
        raise RuntimeError('The callback ABI checks require Python assertions')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--production-link', type=Path, required=True)
    parser.add_argument('--owner-manifest', type=Path)
    args = parser.parse_args()
    if not os.environ.get('RACING_BUILD_SCRATCH'):
        parser.error('Use the workspace storage launcher')
    spec = CONTRACTS[CONTRACT]
    output = ROOT / spec.evidence_dir / uuid.uuid4().hex
    output.mkdir(parents=True)
    print('Contract evidence:', output, flush=True)

    target, original = Callback.original(ROOT)
    measured = args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT, OWNER)
    candidate_receipt = owner_evidence(ROOT, measured, OWNER, spec.rva)
    manifest = read(measured)
    source = (ROOT / OWNER).read_bytes()
    if manifest['inputs'][OWNER] != digest(source):
        raise ValueError('Owner changed during compilation')
    candidate_item = manifest['objects'][OWNER]
    candidate = (ROOT / candidate_item['object']).read_bytes()
    if digest(candidate) != candidate_item['sha256']:
        raise ValueError('Changed independently compiled owner')

    report_bytes = args.production_link.read_bytes()
    report = json.loads(report_bytes)
    image = Path(report['image'])
    map_path = image.with_name('link.map')
    if report['state'] != 'linked_vendor_unverified' or digest(image.read_bytes()) != report['image_sha256']:
        raise ValueError('Expected authenticated production link')
    authenticated(report, map_path)
    production = Coff(authenticated(report, image.with_name('platform.obj')))
    if production.function(CALLBACK) != Coff(candidate).function(CALLBACK):
        raise ValueError('Independent callback differs from the actual production link input')
    linked = Callback.linked(image, map_path)
    production_body = linked.verify_body(production)
    registration = linked.linked_pointer(map_path, production, '_WinMain@16')

    compiler = toolchain(ROOT)
    env = compiler_environment(compiler)
    negative_source = mutate_statement(source, 'Game_WindowProc', 'int cy = GetSystemMetrics(SM_CYSCREEN);',
                                       'GetSystemMetrics(SM_CYSCREEN)', '(GetSystemMetrics(SM_CYSCREEN) + 1)')
    negative_item = compile_control(output, 'negative', OWNER, candidate_item, negative_source, env)
    negative = (ROOT / negative_item['object']).read_bytes()
    if (digest(negative) != negative_item['sha256']
            or Coff(candidate).function(CALLBACK) == Coff(negative).function(CALLBACK)):
        raise ValueError('Mutation must produce a different callback body')
    native_results = native(output, report, dict(candidate=candidate, negative=negative), compiler, env)
    negative_link = Callback.linked(output / 'negative/smoke.exe', output / 'negative/smoke.map')
    cases = compare(original, dict(candidate=linked, negative=negative_link))
    result = dict(target=target, sources=dict(candidate=digest(source), negative=digest(negative_source)),
                  cases=cases, native=native_results, candidate_comparison=candidate_receipt,
                  control_compilations=dict(negative=negative_item), production_link_sha256=digest(report_bytes),
                  production_callback=dict(winmain_registration_pointer_rva=registration, **production_body))
    (output / 'result.json').write_text(json.dumps(result, indent=2) + '\n')

    failures = [case['case'] for case in cases if not all(
        case['comparisons']['candidate'][key] for key in ('final_equal', 'ordered_writes_equal'))]
    detections = sum(not case['comparisons']['negative']['final_equal'] for case in cases)
    exits = {role: row['exit_code'] for role, row in native_results.items()}
    if failures or not detections or exits != {'candidate': 0, 'negative': spec.negative_exit}:
        raise ValueError(f'First candidate differences: {failures[:5]}. Mutation detections: {detections}. '
                         f'Native exits: {exits}. See {output / "result.json"}.')
    print(f'{len(cases)} cases passed, {detections} detected the mutation, and real Win32 dispatch passed.')


if __name__ == '__main__':
    run()
