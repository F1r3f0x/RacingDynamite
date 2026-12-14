"""Verify table-walker effects and native callers with the complete C owner."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'tools'))
from build_link_host import verified_host
from matching_build import toolchain, windows_path
from matching_core import Coff
from port_records import bootstrap
from port_behavior import build_contract_owner, owner_evidence
from lisa_port_contract import mutate_statement
from vendor_runtime import rename_imports

OWNER = 'decomp/src/graphics_table_walk.c'


def read(path):
    return json.loads(path.read_bytes())


def digest(data):
    return hashlib.sha256(data).hexdigest()


def compiler_environment(compiler):
    env = {k: v for k, v in os.environ.items()
           if k.upper() not in ('CL', '_CL_', 'LINK', '_LINK_', '_LIB_', 'LIBPATH')}
    env.update(WINEDEBUG='-all', WINEPREFIX=os.environ['IGNITION_MATCH_WINEPREFIX'],
               INCLUDE=windows_path(compiler/'include'), LIB=windows_path(compiler/'lib'))
    return env


def compile_negative(output, owner, wrong):
    obj = output/'wrong-operation.obj'
    measured = owner['command']
    if measured[-2:] != ['/Fo'+windows_path(ROOT/owner['object']), windows_path(ROOT/OWNER)]:
        raise ValueError('Unexpected complete-owner compiler input/output')
    compiler = toolchain(ROOT)
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as temp:
        source = Path(temp)/'graphics_table_walk.c'
        source.write_bytes(wrong)
        command = [*measured[:-2], '/Fo'+windows_path(obj), windows_path(source)]
        with (output/'wrong-operation-compiler.log').open('wb') as log:
            subprocess.run(command, cwd=output, env=compiler_environment(compiler), stdout=log,
                           stderr=subprocess.STDOUT, check=True, timeout=120)
    return dict(object=obj.relative_to(ROOT).as_posix(), sha256=digest(obj.read_bytes()),
                source_sha256=digest(wrong), command=command)


def native_smoke(output, variants, report, kind, symbol):
    compiler = toolchain(ROOT)
    host, _ = verified_host(ROOT, compiler)
    if report['state'] != 'linked_vendor_unverified':
        raise ValueError('Supply a verified production link report')
    image = Path(report['image'])
    if digest(image.read_bytes()) != report['image_sha256']:
        raise ValueError('Changed production image')
    vendor = image.parent
    support = read(vendor/'arguments.json')
    env = compiler_environment(compiler)
    driver = output/'driver.obj'
    driver_command = ['wine', str(compiler/'bin/CL.EXE'), '/nologo', '/c', '/TC', '/O2', '/Gy',
        '/DTEST_'+kind.upper(), '/I'+windows_path(ROOT/'decomp/include'), '/Fo'+windows_path(driver),
        windows_path(Path(__file__).with_name('caller.c'))]
    with (output/'driver-compiler.log').open('wb') as log:
        subprocess.run(driver_command, env=env, check=True, stdout=log, stderr=subprocess.STDOUT)
    results = {}
    for name, item in variants.items():
        directory = output/name
        directory.mkdir()
        raw = (ROOT/item['object']).read_bytes()
        if digest(raw) != item['sha256']:
            raise ValueError('Changed complete owner object')
        args = ['/NOLOGO', '/ENTRY:mainCRTStartup', '/SUBSYSTEM:CONSOLE', '/MACHINE:I386',
                '/OPT:REF', '/INCREMENTAL:NO', '/OUT:smoke.exe', '/MAP:smoke.map', 'driver.obj']
        shutil.copyfile(driver, directory/'driver.obj')
        for arg in support:
            if arg.startswith('/') or not arg.lower().endswith(('.obj', '.lib')):
                continue
            if Path(arg).name != arg:
                raise ValueError('Expected a local production linker input')
            if arg == 'graphics_table_walk.obj':
                bound, _ = rename_imports(raw)
                if Coff(bound).function(symbol) != Coff(raw).function(symbol):
                    raise ValueError('Binding altered the tested body or relocations')
                (directory/arg).write_bytes(bound)
            else:
                data = (vendor/arg).read_bytes()
                if digest(data) != report['artifact_hashes'].get(str(vendor/arg)):
                    raise ValueError('Changed production linker input: '+arg)
                (directory/arg).write_bytes(data)
            args.append(arg)
        if 'graphics_table_walk.obj' not in args or 'graphics_resources.obj' not in args:
            raise ValueError('Native link omits a complete production owner')
        (directory/'smoke.rsp').write_text(''.join('"'+a+'"\n' for a in args), encoding='cp1252')
        with (directory/'link.log').open('wb') as log:
            subprocess.run([str(host), str(compiler/'bin/LINK.EXE'), '@smoke.rsp'], cwd=directory,
                env=env, stdout=log, stderr=subprocess.STDOUT, check=True, timeout=180)
        smoke = directory/'smoke.exe'
        result = subprocess.run(['wine', str(smoke)], cwd=directory, env=env,
                                capture_output=True, timeout=60)
        (directory/'run.log').write_bytes(result.stdout+result.stderr)
        results[name] = dict(exit_code=result.returncode, image_sha256=digest(smoke.read_bytes()))
    (output/'driver.json').write_text(json.dumps(dict(command=driver_command,
        source_sha256=digest(Path(__file__).with_name('caller.c').read_bytes()),
        object_sha256=digest(driver.read_bytes())), indent=2)+'\n')
    return results


def main(kind):
    if not __debug__:
        raise RuntimeError('Differential checks require Python assertions')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--production-link', type=Path, required=True)
    parser.add_argument('--owner-manifest', type=Path)
    args = parser.parse_args()
    if not os.environ.get('RACING_BUILD_SCRATCH'):
        parser.error('Use the workspace storage launcher')
    bootstrap(ROOT)
    from contract import Oracle, TARGETS
    rva, _, symbol, _ = TARGETS[kind]
    oracle = Oracle(ROOT, kind)
    output = ROOT/('build/gfx-table-'+kind+'-contract')/uuid.uuid4().hex
    output.mkdir(parents=True)
    print('Contract evidence:', output, flush=True)
    source = (ROOT/OWNER).read_bytes()
    if kind == 'next':
        wrong = mutate_statement(source, symbol.removeprefix('_'),
            'if (*slot != 0)', '!=', '==')
    else:
        wrong = mutate_statement(source, symbol.removeprefix('_'),
            '*(volatile uint32_t *)(storage + (uint32_t)index * 4u) = 0;', '= 0', '= 0xDEADBEEFu')
    manifest_path = args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT, OWNER)
    receipt = owner_evidence(ROOT, manifest_path, OWNER, rva)
    (output/'candidate.json').write_text(json.dumps(receipt, indent=2)+'\n')
    manifest = read(manifest_path)
    if manifest['inputs'][OWNER] != digest(source):
        raise ValueError('Owner changed during compilation')
    objects = {'candidate': manifest['objects'][OWNER]}
    objects['negative'] = compile_negative(output, objects['candidate'], wrong)
    variants = {}
    for name, item in objects.items():
        raw = (ROOT/item['object']).read_bytes()
        if digest(raw) != item['sha256']:
            raise ValueError('Changed complete owner: '+name)
        variants[name] = oracle.linked_body(raw)
    if variants['candidate'] == variants['negative']:
        raise ValueError('Mutation did not alter the tested function')
    cases = oracle.compare(variants)
    native = native_smoke(output, objects, read(args.production_link), kind, symbol)
    result = dict(target=oracle.target['sha256'].lower(),
        sources={'candidate': digest(source), 'negative': digest(wrong)},
        cases=cases, native=native, candidate_comparison=receipt,
        negative_compilation=objects['negative'],
        production_link_sha256=digest(args.production_link.read_bytes()))
    (output/'result.json').write_text(json.dumps(result, indent=2)+'\n')
    failures = [row['case'] for row in cases if not all(row['comparisons']['candidate'][key]
                for key in ('final_equal', 'ordered_writes_equal'))]
    detections = sum(not row['comparisons']['negative']['final_equal'] for row in cases)
    if failures or not detections or {k: v['exit_code'] for k, v in native.items()} != {'candidate': 0, 'negative': 42}:
        raise ValueError(f'Failures {failures}; mutation detections {detections}; native {native}')
    print(f'{len(cases)} cases passed; {detections} detected the mutation. Native caller passed.')
