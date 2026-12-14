"""Replay the sample reciprocal and native envelope caller with VC4.2."""

import argparse
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))

from build_link_host import verified_host
from lisa_port_contract import compiler_environment, digest, mutate_statement, read
from matching_build import toolchain, windows_path
from matching_core import Coff
from port_behavior import build_contract_owner, owner_evidence
from port_records import bootstrap
from vendor_runtime import game_map, rename_imports
from contract import CALLER_SYMBOL, Oracle, RVA, SYMBOL, body
import pefile

OWNER = 'decomp/src/audio.c'


def logged(command, output, *, cwd, env):
    with output.open('wb') as log:
        subprocess.run(command, cwd=cwd, env=env, stdout=log, stderr=subprocess.STDOUT,
                       check=True, timeout=180)


def compile_mutation(output, measured, source, env):
    if measured['command'][-2:] != [
            '/Fo' + windows_path(ROOT / measured['object']), windows_path(ROOT / OWNER)]:
        raise ValueError('Unexpected measured complete-owner command')
    obj = output / 'mutation.obj'
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as temp:
        path = Path(temp) / 'audio.c'
        for header in (ROOT / OWNER).parent.glob('*.h'):
            shutil.copyfile(header, path.parent / header.name)
        path.write_bytes(source)
        command = [*measured['command'][:-2], '/Fo' + windows_path(obj), windows_path(path)]
        logged(command, output / 'mutation-compiler.log', cwd=output, env=env)
    return dict(object=obj.relative_to(ROOT).as_posix(), sha256=digest(obj.read_bytes()),
                source_sha256=digest(source), command=command)


def check_linked_call(image, map_path, obj):
    pe = pefile.PE(str(image), fast_load=True)
    symbols = game_map(map_path.read_text())
    primitive, caller = (symbols[name]['address'] - pe.OPTIONAL_HEADER.ImageBase
                         for name in (SYMBOL, CALLER_SYMBOL))
    code = body(obj)
    if pe.get_data(primitive, len(code)) != code:
        raise ValueError('Linked reciprocal differs from the tested body')
    _, refs = Coff(obj).function(CALLER_SYMBOL)
    offset, = [offset for offset, target, kind in refs if (target, kind) == (SYMBOL, 20)]
    call = pe.get_data(caller + offset - 1, 5)
    if call[0] != 0xE8 or caller + offset + 4 + struct.unpack_from('<i', call, 1)[0] != primitive:
        raise ValueError('Linked envelope builder does not call the tested reciprocal')
    return dict(reciprocal_rva=primitive, caller_rva=caller, call_rva=caller + offset - 1)


def native(output, objects, report, compiler, env):
    host, _ = verified_host(ROOT, compiler)
    image = Path(report['image'])
    if report['state'] != 'linked_vendor_unverified' or digest(image.read_bytes()) != report['image_sha256']:
        raise ValueError('Expected authenticated production link inputs')
    support = image.parent
    hashes = report['artifact_hashes']
    arguments = support / 'arguments.json'
    if digest(arguments.read_bytes()) != hashes[str(arguments)]:
        raise ValueError('Production linker arguments changed')
    inputs = [arg for arg in read(arguments)
              if not arg.startswith('/') and arg.lower().endswith(('.obj', '.lib'))]
    if 'audio.obj' not in inputs or any(Path(arg).name != arg for arg in inputs):
        raise ValueError('Expected local production link inputs with audio.obj')
    driver = output / 'driver.obj'
    command = ['wine', str(compiler / 'bin/CL.EXE'), '/nologo', '/c', '/TC', '/O2', '/Gy',
               '/I' + windows_path(ROOT / 'decomp/include'), '/Fo' + windows_path(driver),
               windows_path(Path(__file__).with_name('caller.c'))]
    logged(command, output / 'driver-compiler.log', cwd=output, env=env)
    (output / 'driver.json').write_text(json.dumps(dict(command=command,
        object_sha256=digest(driver.read_bytes())), indent=2) + '\n')

    results = {}
    for name, item in objects.items():
        directory = output / name
        directory.mkdir()
        raw = (ROOT / item['object']).read_bytes()
        if digest(raw) != item['sha256']:
            raise ValueError('Complete owner object changed')
        bound, _ = rename_imports(raw)
        if any(Coff(bound).function(symbol) != Coff(raw).function(symbol)
               for symbol in (SYMBOL, CALLER_SYMBOL)):
            raise ValueError('Binding changed tested instructions or call references')
        for arg in inputs:
            if arg == 'audio.obj':
                data = bound
            else:
                data = (support / arg).read_bytes()
                if digest(data) != hashes[str(support / arg)]:
                    raise ValueError('Production linker input changed: ' + arg)
            (directory / arg).write_bytes(data)
        shutil.copyfile(driver, directory / 'driver.obj')
        args = ['/NOLOGO', '/ENTRY:mainCRTStartup', '/SUBSYSTEM:CONSOLE', '/MACHINE:I386',
                '/OPT:REF', '/INCREMENTAL:NO', '/OUT:smoke.exe', '/MAP:smoke.map', 'driver.obj', *inputs]
        (directory / 'smoke.rsp').write_text(''.join(f'"{a}"\n' for a in args), encoding='cp1252')
        logged([str(host), str(compiler / 'bin/LINK.EXE'), '@smoke.rsp'],
               directory / 'link.log', cwd=directory, env=env)
        smoke = directory / 'smoke.exe'
        addresses = check_linked_call(smoke, directory / 'smoke.map', raw)
        result = subprocess.run(['wine', str(smoke)], cwd=directory, env=env,
                                capture_output=True, timeout=60)
        (directory / 'run.log').write_bytes(result.stdout + result.stderr)
        results[name] = dict(exit_code=result.returncode, image_sha256=digest(smoke.read_bytes()), **addresses)
    return results


def main():
    if not __debug__:
        raise RuntimeError('Differential checks require Python assertions')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--production-link', type=Path, required=True)
    parser.add_argument('--owner-manifest', type=Path)
    args = parser.parse_args()
    if not os.environ.get('RACING_BUILD_SCRATCH'):
        parser.error('Use the workspace storage launcher')
    bootstrap(ROOT)
    compiler = toolchain(ROOT)
    env = compiler_environment(compiler)
    oracle = Oracle(ROOT)
    output = ROOT / 'build/audio-reciprocal-contract' / uuid.uuid4().hex
    output.mkdir(parents=True)
    print('Contract evidence:', output, flush=True)

    source = (ROOT / OWNER).read_bytes()
    wrong = mutate_statement(source, SYMBOL[1:],
        'return quotient + (remainder == divisor - 1u);', '==', '>')
    manifest_path = args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT, OWNER)
    receipt = owner_evidence(ROOT, manifest_path, OWNER, RVA)
    manifest = read(manifest_path)
    if manifest['inputs'][OWNER] != digest(source):
        raise ValueError('Owner changed during compilation')
    candidate = manifest['objects'][OWNER]
    objects = dict(candidate=candidate, negative=compile_mutation(output, candidate, wrong, env))
    variants = {}
    for name, item in objects.items():
        raw = (ROOT / item['object']).read_bytes()
        if digest(raw) != item['sha256']:
            raise ValueError('Changed complete owner object')
        variants[name] = body(raw)
    if variants['candidate'] == variants['negative']:
        raise ValueError('Mutation produced identical instructions')
    cases = oracle.compare(variants)
    native_results = native(output, objects, read(args.production_link), compiler, env)
    result = dict(target=oracle.target['sha256'].lower(),
        sources=dict(candidate=digest(source), negative=digest(wrong)), cases=cases,
        native=native_results, candidate_comparison=receipt, negative_compilation=objects['negative'],
        production_link_sha256=digest(args.production_link.read_bytes()))
    (output / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    failures = [row['case'] for row in cases if not all(
        row['comparisons']['candidate'][key] for key in ('final_equal', 'ordered_writes_equal'))]
    detections = sum(not row['comparisons']['negative']['final_equal'] for row in cases)
    if failures or not detections or {n: v['exit_code'] for n, v in native_results.items()} != {
            'candidate': 0, 'negative': 42}:
        raise ValueError(f'Failures {failures}; mutation detections {detections}; native {native_results}')
    print(f'{len(cases)} cases passed, {detections} detected the mutation, and the native caller passed.')


if __name__ == '__main__':
    main()
