"""Pinned VC4.2 candidate builds of complete production translation units."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import uuid
from matching_core import sha

ROOT = Path(__file__).resolve().parents[1]


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_suffix('.tmp')
    temporary.write_text(json.dumps(value, indent=2, sort_keys=True)+'\n', encoding='utf-8', newline='\n')
    temporary.replace(path)


def toolchain(root=ROOT):
    location = Path(os.environ.get('IGNITION_VC42', root.parent/'toolchain/msvc420')).resolve()
    lock = json.loads((root/'decomp/toolchain.lock.json').read_text(encoding='utf-8'))
    for name, expected in lock['files'].items():
        path = location/name
        if not path.is_file() or sha(path.read_bytes()) != expected:
            raise ValueError('Missing or modified VC4.2 component: '+str(path))
    return location


def input_hashes(root=ROOT):
    # Conservative closure: all production sources/headers, matching tools and policy.
    names = ['AGENTS.md', 'decomp/target.json', 'decomp/matching.json', 'decomp/toolchain.lock.json',
             'decomp/modules.json', 'decomp/imports.json', 'docs/workflow.md']
    if (root / 'docs/c_first_matching.md').exists():
        names.append('docs/c_first_matching.md')
    for recipe in ('decomp/renderer_state.json', 'decomp/lisa_raster_state.json',
                   'decomp/lisa_shaded_state.json', 'decomp/lisa_line_state.json',
                   'decomp/lisa_quad_state.json', 'decomp/lisa_context_state.json',
                   'decomp/lisa_perspective_state.json', 'decomp/lisa_flat_tail_state.json',
                   'decomp/renderer_sprite_scratch.json',
                   'decomp/input_gear_state.json', 'decomp/input_axis_state.json',
                   'decomp/input_timer_state.json'):
        if (root / recipe).exists():
            names.append(recipe)
    zero_inputs = ['decomp/zero_fill.json', 'decomp/metadata/windows_zero_fill.c',
                   'decomp/include/windows_zero_fill.h']
    if any((root / name).exists() for name in zero_inputs):
        names += zero_inputs  # A partial/missing component fails closed on read.
    initializer_debug_inputs = ['decomp/lisa_initializer_debug.json', 'tools/lisa_initializer_debug.py']
    if any((root / name).exists() for name in initializer_debug_inputs):
        names += initializer_debug_inputs
    native_absence_inputs = ['decomp/native_fpo_absence.json', 'tools/native_fpo_absence.py']
    if any((root / name).exists() for name in native_absence_inputs):
        names += native_absence_inputs
    graphics_fpo_inputs = ['decomp/graphics_fpo_parameters.json', 'tools/graphics_fpo_parameters.py']
    if any((root / name).exists() for name in graphics_fpo_inputs):
        names += graphics_fpo_inputs
    if any((root / name).exists() for name in ('decomp/code_order.json', 'tools/code_order.py')):
        names += ['decomp/code_order.json']
    names += [p.relative_to(root).as_posix() for p in (root/'docs/ghidra').glob('*.md') if p.name != 'functions.md']
    names += [p.relative_to(root).as_posix() for p in (root/'decomp').rglob('*') if p.is_file() and p.suffix in ('.c','.h','.cpp','.asm')]
    names += [p.relative_to(root).as_posix() for p in (root/'docs/library').glob('*.json')]
    if (root/'decomp/runtime_providers.json').exists():
        names.append('decomp/runtime_providers.json')
    if (root/'decomp/compiler_calibration.json').exists():
        names.append('decomp/compiler_calibration.json')
    names += [p.relative_to(root).as_posix() for p in (root/'tools').glob('*.py')]
    if (root / 'tools/build_link_host.py').exists():
        names += ['tools/link_host/wibo-drive.patch', 'tools/link_host/wibo-heap.patch']
    if (root / 'tools/windows_debug.py').exists():
        names.append('tools/pdb_seed.c')
    if (root / 'tools/link_debug_paths.py').exists():
        names.append('tools/link_clock.c')
    return {n:sha((root/n).read_bytes()) for n in sorted(set(names))}


def windows_path(path):
    return 'Z:' + str(Path(path).resolve()).replace('/', '\\') if os.name != 'nt' else str(path)


def processor_options(root, config):
    """Evidence-backed CPU candidates apply only to complete owned units."""
    profiles = config.get('translation_units', {})
    if not isinstance(profiles, dict):
        raise ValueError('Translation-unit processor profiles must be a mapping')
    if not profiles:
        return {}
    from module_ownership import load
    from windows_tracking import inside
    sources = {m['source'] for m in load(root).values() if m['build_mode'] == 'direct'}
    result = {}
    for source, profile in profiles.items():
        if source not in sources or not inside(root, source).is_file():
            raise ValueError('Processor profile requires a complete owned translation unit: '+str(source))
        if not isinstance(profile, dict) or set(profile) != {'processor', 'evidence'}:
            raise ValueError('Processor profile requires processor and evidence: '+source)
        processor = profile['processor']
        if processor not in ('/G3', '/G4', '/G5', '/GB'):
            raise ValueError('Unsupported translation-unit processor candidate: '+str(processor))
        evidence = profile['evidence']
        if not isinstance(evidence, str) or not inside(root, evidence).is_file():
            raise ValueError('Missing processor profile evidence: '+source)
        result[source] = processor
    return result


def compile_logged(command, log, env):
    # Wine services can retain a pipe after CL exits. Give every invocation its
    # own log so the foreground compiler determines completion and timeout.
    with log.open('wb') as stream:
        return subprocess.run(command, cwd=log.parent, env=env, stdout=stream,
                              stderr=subprocess.STDOUT, timeout=120)


def build(root=ROOT, sources=None):
    from windows_tracking import load_target, connect
    load_target(root)
    compiler = toolchain(root)
    config = json.loads((root/'decomp/matching.json').read_text(encoding='utf-8'))
    processors = processor_options(root, config)
    if sources is None:
        with connect(root) as conn:
            sources = [r[0] for r in conn.execute("SELECT DISTINCT source_path FROM functions WHERE analysis_stage='reconstructed' ORDER BY source_path")]
    directory = root/'build/matching'/uuid.uuid4().hex
    directory.mkdir(parents=True)
    env = os.environ.copy()
    for key in list(env):
        if key.upper() in ('CL', '_CL_', 'INCLUDE', 'LIB'):
            del env[key]
    env['INCLUDE'] = windows_path(compiler/'include')
    env['LIB'] = windows_path(compiler/'lib')
    prefix = []
    if os.name != 'nt':
        wine = shutil.which('wine')
        if not wine:
            raise ValueError('Wine required to run the pinned Windows compiler')
        prefix = [wine]
        env.update(WINEDEBUG='-all', WINEPREFIX=os.environ.get('IGNITION_MATCH_WINEPREFIX',str(root.parent/'runtime/wine-msvc420')))
    manifest = dict(schema_version=1, profile=config['profile'], qualified=config['qualified'],
                    inputs=input_hashes(root), toolchain_lock=sha((root/'decomp/toolchain.lock.json').read_bytes()),
                    host=dict(os=os.name, wine=subprocess.check_output(prefix+['--version'],text=True).strip() if prefix else None),
                    implicit_compiler_options={k: v for k, v in env.items() if k.upper() in ('CL', '_CL_')},
                    objects={})
    for source in sources:
        output = directory/(Path(source).stem+'.obj')
        if any(v.get('object') == str(output.relative_to(root)) for v in manifest['objects'].values()):
            raise ValueError('Duplicate translation-unit basename')
        path = (root/source).resolve()
        if not path.is_relative_to((root/'decomp').resolve()) or path.suffix not in ('.c','.cpp'):
            raise ValueError('Expected complete production translation unit')
        flags = list(config['flags'])
        if source in processors:
            flags.append(processors[source])
        if path.suffix == '.cpp':
            flags = ['/TP' if f == '/TC' else f for f in flags]
        command = prefix+[str(compiler/'bin/CL.EXE'), *flags, '/I'+windows_path(root/'decomp/include'), '/Fo'+windows_path(output), windows_path(path)]
        log = directory/(path.stem+'.log')
        result = compile_logged(command, log, env)
        manifest['objects'][source] = dict(command=command, processor_override=processors.get(source), exit_code=result.returncode,
            log=log.relative_to(root).as_posix(), object=output.relative_to(root).as_posix(),
            sha256=sha(output.read_bytes()) if result.returncode == 0 and output.is_file() else None)
        print(('COMPILED ' if manifest['objects'][source]['sha256'] else 'BLOCKED ')+source,flush=True)
    from vendor_objects import ABI_CHECK, validate_abi_check
    if (root / ABI_CHECK).is_file():
        abi_obj, abi_log = directory/'runtime-abi-check.obj', directory/'runtime-abi-check.log'
        command = prefix+[str(compiler/'bin/CL.EXE'), *config['flags'],
            '/I'+windows_path(root/'decomp/include'), '/Fo'+windows_path(abi_obj), windows_path(root/ABI_CHECK)]
        result = compile_logged(command, abi_log, env)
        if result.returncode or not abi_obj.is_file():
            raise ValueError('Runtime ABI assertions failed: '+str(abi_log))
        proof = dict(source=ABI_CHECK, source_sha256=sha((root/ABI_CHECK).read_bytes()),
            toolchain_lock=manifest['toolchain_lock'], command=command,
            object=abi_obj.relative_to(root).as_posix(), sha256=sha(abi_obj.read_bytes()),
            log=abi_log.relative_to(root).as_posix(), log_sha256=sha(abi_log.read_bytes()))
        validate_abi_check(root, proof)
        manifest['runtime_abi'] = proof
    toolchain(root)
    if manifest['inputs'] != input_hashes(root):
        raise ValueError('Inputs changed during compilation')
    write_json(directory/'build.json', manifest)
    print('Build manifest:', directory/'build.json')
    return directory/'build.json'
