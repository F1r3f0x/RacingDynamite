"""Native link recipe with the same canonical CRT names as production.

Preserve the raw /TC compiler objects. The authenticated production binder only
renames undefined runtime symbols, retaining every code/data byte and relocation
site. Verify the callback against the exact expected canonical new alias. The
native adapter independently authenticates the locked new wrapper and its ABI.
"""
import json,shutil,subprocess
from pathlib import Path
from port_leaf_contract import ROOT,logged,verified_host,digest,Coff,rename_imports,windows_path

def link_controls(output, variants, report, fixture, owner, caller_owner, caller_symbol, symbol, compiler, env,
           targets, data_targets, runtime, checked):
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

    driver = output / 'driver-unbound.obj'
    command = ['wine', str(compiler / 'bin/CL.EXE'), '/nologo', '/c', '/TC', '/O2', '/Gy',
               '/I' + windows_path(ROOT / 'decomp/include'), '/Fo' + windows_path(driver),
               windows_path(fixture)]
    logged(command, output / 'driver-compiler.log', env)
    (output / 'driver.json').write_text(json.dumps(dict(command=command,
        source_sha256=digest(fixture.read_bytes()), object_sha256=digest(driver.read_bytes())), indent=2) + '\n')

    driver_raw = driver.read_bytes()
    driver_bound, driver_aliases = rename_imports(driver_raw)
    linked_driver = output / 'driver.obj'
    with linked_driver.open('xb') as stream:
        stream.write(driver_bound)
    driver_binding = dict(compiled_object=driver.name, compiled_sha256=digest(driver_raw),
                          link_object=linked_driver.name, linked_sha256=digest(driver_bound),
                          canonical_undefined_aliases=driver_aliases)
    (output / 'driver-binding.json').write_text(json.dumps(driver_binding, indent=2) + '\n')
    results = {}
    for name, raw in variants.items():
        directory = output / name
        directory.mkdir()
        bound, aliases = rename_imports(raw)
        original_body, original_refs = Coff(raw).function(symbol)
        expected_refs = [(at, '??2@YAPAXI@Z' if key == '_Crt_New' else key, kind)
                         for at, key, kind in original_refs]
        if [(kind, original_body[at-1]) for at, key, kind in original_refs if key == '_Crt_New'] != [(20, 0xe8)]:
            raise ValueError('Expected one original cdecl new call in this complete callback')
        if Coff(bound).function(symbol) != (original_body, expected_refs):
            raise ValueError('Canonical runtime binding changed code or another relocation')
        binding = dict(unbound_sha256=digest(raw), linked_sha256=digest(bound),
                       canonical_undefined_aliases=aliases,
                       tested_code_sha256=digest(original_body),
                       raw_relocations=original_refs, linked_relocations=expected_refs,
                       driver=driver_binding)
        for arg in inputs:
            if arg == leaf_obj:
                data = bound
            else:
                data = (support / arg).read_bytes()
                if digest(data) != hashes[str(support / arg)]:
                    raise ValueError('Production linker input changed: ' + arg)
            (directory / arg).write_bytes(data)
        shutil.copyfile(linked_driver, directory / 'driver.obj')
        args = ['/NOLOGO', '/ENTRY:mainCRTStartup', '/SUBSYSTEM:CONSOLE', '/MACHINE:I386',
                '/OPT:REF', '/INCREMENTAL:NO', '/OUT:smoke.exe', '/MAP:smoke.map', *section_merges, 'driver.obj', *inputs]
        (directory / 'smoke.rsp').write_text(''.join(f'"{a}"\n' for a in args), encoding='cp1252')
        logged([str(host), str(compiler / 'bin/LINK.EXE'), '@smoke.rsp'], directory / 'link.log', env)
        smoke = directory / 'smoke.exe'
        addresses = checked(smoke, directory / 'smoke.map', Coff(bound).function(symbol),
                                      (directory / caller_obj).read_bytes(), caller_symbol, symbol,
                                      targets, data_targets, runtime)
        result = subprocess.run(['wine', str(smoke)], cwd=directory, env=env,
                                capture_output=True, timeout=60)
        (directory / 'run.log').write_bytes(result.stdout + result.stderr)
        results[name] = dict(exit_code=result.returncode, image_sha256=digest(smoke.read_bytes()), canonical_runtime_binding=binding, **addresses)
    return results
