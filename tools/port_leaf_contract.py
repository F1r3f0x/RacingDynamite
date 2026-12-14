"""Replay a C function and its direct calls from a complete production owner."""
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

import pefile

from build_link_host import verified_host
from lisa_port_contract import compiler_environment, digest, mutate_statement, read
from matching_build import toolchain, windows_path
from matching_core import Coff
from port_behavior import CONTRACTS, build_contract_owner, owner_evidence
from port_records import ROOT
from vendor_runtime import game_map, rename_imports


def bind_body(function, entry, calls, data):
    code, refs = function
    expected = {(name, 20) for name in calls} | {(name, 6) for name in data}
    if {(name, kind) for _, name, kind in refs} != expected:
        raise ValueError('Unexpected call or data relocations in the scoped body')
    if not refs:
        return code
    linked = bytearray(code)
    for offset, name, kind in refs:
        addend, = struct.unpack_from('<i', code, offset)
        if kind == 20:
            if offset == 0 or code[offset - 1] != 0xE8:
                raise ValueError('Expected a direct REL32 call to ' + name)
            value = calls[name] - (entry + offset + 4) + addend
        else:
            value = data[name] + addend
        struct.pack_into('<I', linked, offset, value & 0xffffffff)
    return bytes(linked)


def logged(command, log_path, env, timeout=180):
    with log_path.open('wb') as log:
        subprocess.run(command, cwd=log_path.parent, env=env, stdout=log,
                       stderr=subprocess.STDOUT, check=True, timeout=timeout)


def compile_control(output, name, owner, item, source, env):
    obj = output / (name + '.obj')
    command = item['command']
    if command[-2:] != ['/Fo' + windows_path(ROOT / item['object']), windows_path(ROOT / owner)]:
        raise ValueError('Unexpected measured owner invocation')
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as temp:
        path = Path(temp) / Path(owner).name
        for header in (ROOT / owner).parent.glob('*.h'):
            shutil.copyfile(header, path.parent / header.name)
        path.write_bytes(source)
        command = [*command[:-2], '/Fo' + windows_path(obj), windows_path(path)]
        logged(command, output / (name + '-compiler.log'), env)
    return dict(object=obj.relative_to(ROOT).as_posix(), sha256=digest(obj.read_bytes()),
                source_sha256=digest(source), command=command)


def check_linked_call(image, map_path, function, caller_obj, caller_symbol, symbol,
                      targets, data_targets, runtime):
    pe = pefile.PE(str(image), fast_load=True)
    map_symbols = game_map(map_path.read_text())
    base = pe.OPTIONAL_HEADER.ImageBase
    primitive, caller = (map_symbols[name]['address'] - base for name in (symbol, caller_symbol))
    calls = {name: map_symbols[name]['address'] for name in targets}
    data = {name: map_symbols[name]['address'] for name in data_targets}
    body = bind_body(function, base + primitive, calls, data)
    if pe.get_data(primitive, len(body)) != body:
        raise ValueError('Linked function differs from the tested body or calls')
    providers = {}
    for name, (member, code) in runtime.items():
        actual_owner = map_symbols[name]['owner']
        rva = calls[name] - base
        if actual_owner.lower() != ('libc:' + member).lower() or pe.get_data(rva, len(code)) != code:
            raise ValueError('Linked compiler helper differs from locked LIBC.LIB: ' + name)
        providers[name] = dict(owner=actual_owner, rva=rva, body_sha256=digest(code))
    caller_code, refs = Coff(caller_obj).function(caller_symbol)
    offsets = sorted(offset for offset, target, kind in refs if (target, kind) == (symbol, 20))
    if not offsets:
        raise ValueError('Expected a direct call to the tested function')
    call_sites = []
    for offset in offsets:
        if not 0 < offset <= len(caller_code) - 4 or caller_code[offset - 1] != 0xE8:
            raise ValueError('Expected a direct REL32 caller relocation')
        site = caller + offset - 1
        raw_call = pe.get_data(site, 5)
        if len(raw_call) != 5 or raw_call[0] != 0xE8 or site + 5 + struct.unpack_from('<i', raw_call, 1)[0] != primitive:
            raise ValueError('Linked caller does not call the tested function at each direct site')
        call_sites.append(site)
    return dict(leaf_rva=primitive, caller_rva=caller, call_rva=call_sites[0], call_rvas=call_sites,
                call_targets={name: address - base for name, address in calls.items()},
                data_targets={name: address - base for name, address in data.items()},
                runtime_providers=providers)


def native(output, variants, report, fixture, owner, caller_owner, caller_symbol, symbol, compiler, env,
           targets, data_targets, runtime):
    host, _ = verified_host(ROOT, compiler)
    image = Path(report['image'])
    if report['state'] != 'linked_vendor_unverified' or digest(image.read_bytes()) != report['image_sha256']:
        raise ValueError('Expected authenticated production link inputs')
    support = image.parent
    hashes = report['artifact_hashes']
    arguments = support / 'arguments.json'
    argument_bytes = arguments.read_bytes()
    if digest(argument_bytes) != hashes[str(arguments)]:
        raise ValueError('Production linker arguments changed')
    production_args = json.loads(argument_bytes)
    # Keep the linked data regions contiguous when a caller writes through
    # a boundary between the reconstructed initialized and zero-fill regions.
    section_merges = [arg for arg in production_args if arg.startswith('/MERGE:')]
    inputs = [arg for arg in production_args
              if not arg.startswith('/') and arg.lower().endswith(('.obj', '.lib'))]
    leaf_obj = Path(owner).with_suffix('.obj').name
    caller_obj = Path(caller_owner).with_suffix('.obj').name
    if not {leaf_obj, caller_obj} <= set(inputs) or any(Path(arg).name != arg for arg in inputs):
        raise ValueError('Expected local production link inputs with both complete owners')

    driver = output / 'driver.obj'
    command = ['wine', str(compiler / 'bin/CL.EXE'), '/nologo', '/c', '/TC', '/O2', '/Gy',
               '/I' + windows_path(ROOT / 'decomp/include'), '/Fo' + windows_path(driver),
               windows_path(fixture)]
    logged(command, output / 'driver-compiler.log', env)
    (output / 'driver.json').write_text(json.dumps(dict(command=command,
        source_sha256=digest(fixture.read_bytes()), object_sha256=digest(driver.read_bytes())), indent=2) + '\n')

    results = {}
    for name, raw in variants.items():
        directory = output / name
        directory.mkdir()
        bound, _ = rename_imports(raw)
        if Coff(bound).function(symbol) != Coff(raw).function(symbol):
            raise ValueError('Binding changed the tested leaf')
        for arg in inputs:
            if arg == leaf_obj:
                data = bound
            else:
                data = (support / arg).read_bytes()
                if digest(data) != hashes[str(support / arg)]:
                    raise ValueError('Production linker input changed: ' + arg)
            (directory / arg).write_bytes(data)
        shutil.copyfile(driver, directory / 'driver.obj')
        args = ['/NOLOGO', '/ENTRY:mainCRTStartup', '/SUBSYSTEM:CONSOLE', '/MACHINE:I386',
                '/OPT:REF', '/INCREMENTAL:NO', '/OUT:smoke.exe', '/MAP:smoke.map', *section_merges, 'driver.obj', *inputs]
        (directory / 'smoke.rsp').write_text(''.join(f'"{a}"\n' for a in args), encoding='cp1252')
        logged([str(host), str(compiler / 'bin/LINK.EXE'), '@smoke.rsp'], directory / 'link.log', env)
        smoke = directory / 'smoke.exe'
        addresses = check_linked_call(smoke, directory / 'smoke.map', Coff(raw).function(symbol),
                                      (directory / caller_obj).read_bytes(), caller_symbol, symbol,
                                      targets, data_targets, runtime)
        result = subprocess.run(['wine', str(smoke)], cwd=directory, env=env,
                                capture_output=True, timeout=60)
        (directory / 'run.log').write_bytes(result.stdout + result.stderr)
        results[name] = dict(exit_code=result.returncode, image_sha256=digest(smoke.read_bytes()), **addresses)
    return results


def run(contract_id, owner, caller_owner, caller_symbol, fixture, oracle, mutations, *,
        emulated_entry=0, targets=None, data_targets=None, runtime=None):
    if not __debug__:
        raise RuntimeError('Differential checks require Python assertions')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--production-link', type=Path, required=True)
    parser.add_argument('--owner-manifest', type=Path)
    args = parser.parse_args()
    if not os.environ.get('RACING_BUILD_SCRATCH'):
        parser.error('Use the workspace storage launcher')
    targets = {} if targets is None else targets
    data_targets = {} if data_targets is None else data_targets
    runtime = {} if runtime is None else runtime
    if not runtime.keys() <= targets.keys():
        raise ValueError('A compiler helper needs an approved call target')
    spec = CONTRACTS[contract_id]
    compiler = toolchain(ROOT)
    env = compiler_environment(compiler)
    output = ROOT / spec.evidence_dir / uuid.uuid4().hex
    output.mkdir(parents=True)
    print('Contract evidence:', output, flush=True)

    source = (ROOT / owner).read_bytes()
    controls = {name: mutate_statement(source, spec.coff_symbol[1:], *mutation)
                for name, mutation in mutations.items()}
    manifest_path = args.owner_manifest.resolve() if args.owner_manifest else build_contract_owner(ROOT, owner)
    candidate_receipt = owner_evidence(ROOT, manifest_path, owner, spec.rva)
    manifest = read(manifest_path)
    if manifest['inputs'][owner] != digest(source):
        raise ValueError('Owner changed during compilation')
    candidate = manifest['objects'][owner]
    compiled_controls = {name: compile_control(output, name, owner, candidate, text, env)
                         for name, text in controls.items()}
    variants = {}
    for name, item in dict(candidate=candidate, **compiled_controls).items():
        raw = (ROOT / item['object']).read_bytes()
        if digest(raw) != item['sha256']:
            raise ValueError('Changed complete owner object')
        variants[name] = raw
    bodies = {name: bind_body(Coff(raw).function(spec.coff_symbol), emulated_entry, targets, data_targets)
              for name, raw in variants.items()}
    if any(code == bodies['candidate'] for name, code in bodies.items() if name != 'candidate'):
        raise ValueError('Mutation produced identical instructions')
    cases = oracle.compare(bodies)
    link = args.production_link.read_bytes()
    native_results = native(output, {name: variants[name] for name in ('candidate', 'negative')},
                            json.loads(link), fixture, owner, caller_owner, caller_symbol,
                            spec.coff_symbol, compiler, env, targets, data_targets, runtime)
    result = dict(target=oracle.target['sha256'].lower(),
        sources=dict(candidate=digest(source), **{name: digest(text) for name, text in controls.items()}),
        cases=cases, native=native_results, candidate_comparison=candidate_receipt,
        control_compilations=compiled_controls, production_link_sha256=digest(link))
    (output / 'result.json').write_text(json.dumps(result, indent=2) + '\n')
    failures = [row['case'] for row in cases if not all(
        row['comparisons']['candidate'][key] for key in ('final_equal', 'ordered_writes_equal'))]
    detections = sum(not row['comparisons']['negative']['final_equal'] for row in cases)
    if failures or not detections or {n: v['exit_code'] for n, v in native_results.items()} != {
            'candidate': 0, 'negative': spec.negative_exit}:
        raise ValueError(f'Failures {failures}; mutation detections {detections}; native {native_results}')
    print(f'{len(cases)} cases passed, {detections} detected the mutation, and the native caller passed.')
    return cases
