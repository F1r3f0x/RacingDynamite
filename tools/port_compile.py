"""Parallel pinned VC4.2 candidate builds of complete production translation units."""
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
from queue import Empty, SimpleQueue
import shutil
import subprocess
from threading import Event
import uuid

from matching_build import (
    ROOT,
    compile_logged,
    input_hashes,
    processor_options,
    toolchain,
    windows_path,
    write_json,
)
from matching_core import sha


def _compile_environment(root, compiler, *, env_override=None):
    base = env_override if env_override is not None else os.environ
    env = base.copy()
    for key in list(env):
        if key.upper() in ('CL', '_CL_', 'INCLUDE', 'LIB'):
            del env[key]
    env['INCLUDE'] = windows_path(compiler/'include')
    env['LIB'] = windows_path(compiler/'lib')
    if os.name != 'nt':
        env['WINEDEBUG'] = '-all'
        if 'WINEPREFIX' not in env or env_override is None:
            env['WINEPREFIX'] = env.get('IGNITION_MATCH_WINEPREFIX', str(root.parent/'runtime/wine-msvc420'))
    return env


def _compile_one(root, directory, compiler, prefix, flags, processors, source, env):
    path = (root/source).resolve()
    output = directory/(Path(source).stem + '.obj')
    unit_flags = list(flags)
    if source in processors:
        unit_flags.append(processors[source])
    if path.suffix == '.cpp':
        unit_flags = ['/TP' if f == '/TC' else f for f in unit_flags]
    command = prefix + [
        str(compiler/'bin/CL.EXE'), *unit_flags,
        '/I' + windows_path(root/'decomp/include'),
        '/Fo' + windows_path(output),
        windows_path(path),
    ]
    log = directory/(path.stem + '.log')
    result = compile_logged(command, log, env)
    return dict(
        command=command,
        processor_override=processors.get(source),
        exit_code=result.returncode,
        log=log.relative_to(root).as_posix(),
        object=output.relative_to(root).as_posix(),
        sha256=sha(output.read_bytes()) if result.returncode == 0 and output.is_file() else None,
    )


def compile_units_parallel(root=ROOT, sources=None, *, workers=None, env_override=None):
    """Compile complete translation units with VC4.2 using isolated Wine prefixes when parallel."""
    from windows_tracking import connect, load_target

    load_target(root)
    compiler = toolchain(root)
    config = json_read(root/'decomp/matching.json')
    processors = processor_options(root, config)
    if sources is None:
        with connect(root) as conn:
            sources = [r[0] for r in conn.execute(
                "SELECT DISTINCT source_path FROM functions WHERE analysis_stage='reconstructed' ORDER BY source_path")]
    sources = list(sources)
    directory = root/'build/matching'/uuid.uuid4().hex
    directory.mkdir(parents=True)

    seen_stems = set()
    for source in sources:
        stem = Path(source).stem
        if stem in seen_stems:
            raise ValueError('Duplicate translation-unit basename')
        seen_stems.add(stem)
        path = (root/source).resolve()
        if not path.is_relative_to((root/'decomp').resolve()) or path.suffix not in ('.c', '.cpp'):
            raise ValueError('Expected complete production translation unit')

    prefix = []
    if os.name != 'nt':
        wine = shutil.which('wine')
        if not wine:
            raise ValueError('Wine required to run the pinned Windows compiler')
        prefix = [wine]

    base_env = _compile_environment(root, compiler, env_override=env_override)
    manifest = dict(
        schema_version=1,
        profile=config['profile'],
        qualified=config['qualified'],
        inputs=input_hashes(root),
        toolchain_lock=sha((root/'decomp/toolchain.lock.json').read_bytes()),
        host=dict(os=os.name, wine=subprocess.check_output(prefix + ['--version'], text=True).strip() if prefix else None),
        implicit_compiler_options={k: v for k, v in base_env.items() if k.upper() in ('CL', '_CL_')},
        objects={},
    )

    if workers is None:
        if os.environ.get('RACING_BUILD_SCRATCH') and len(sources) > 1:
            workers = int(os.environ.get('RACING_REPLAY_WORKERS', '6'))
        else:
            workers = 1
    if not 1 <= workers <= 8:
        raise ValueError('Use 1 to 8 compile workers')
    workers = min(workers, max(1, len(sources)))

    compiled = {}
    if workers <= 1 or os.name == 'nt' or not os.environ.get('RACING_BUILD_SCRATCH'):
        for source in sources:
            item = _compile_one(root, directory, compiler, prefix, config['flags'], processors, source, base_env)
            compiled[source] = item
            print(('COMPILED ' if item['sha256'] else 'BLOCKED ') + source, flush=True)
    else:
        from port_behavior import replay_environment

        pending = SimpleQueue()
        for source in sorted(sources, key=lambda s: -(root/s).stat().st_size):
            pending.put(source)
        failed = Event()

        def worker():
            local = []
            with replay_environment() as wine_env:
                worker_env = _compile_environment(root, compiler, env_override=wine_env)
                while not failed.is_set():
                    try:
                        source = pending.get_nowait()
                    except Empty:
                        break
                    try:
                        item = _compile_one(root, directory, compiler, prefix, config['flags'],
                                            processors, source, worker_env)
                    except BaseException:
                        failed.set()
                        raise
                    print(('COMPILED ' if item['sha256'] else 'BLOCKED ') + source, flush=True)
                    local.append((source, item))
            return local

        with ThreadPoolExecutor(max_workers=workers) as pool:
            jobs = [pool.submit(worker) for _ in range(workers)]
            for job in jobs:
                for source, item in job.result():
                    compiled[source] = item

    for source in sources:
        manifest['objects'][source] = compiled[source]

    from vendor_objects import ABI_CHECK, validate_abi_check
    if (root/ABI_CHECK).is_file():
        abi_obj, abi_log = directory/'runtime-abi-check.obj', directory/'runtime-abi-check.log'
        command = prefix + [
            str(compiler/'bin/CL.EXE'), *config['flags'],
            '/I' + windows_path(root/'decomp/include'),
            '/Fo' + windows_path(abi_obj),
            windows_path(root/ABI_CHECK),
        ]
        result = compile_logged(command, abi_log, base_env)
        if result.returncode or not abi_obj.is_file():
            raise ValueError('Runtime ABI assertions failed: ' + str(abi_log))
        proof = dict(
            source=ABI_CHECK,
            source_sha256=sha((root/ABI_CHECK).read_bytes()),
            toolchain_lock=manifest['toolchain_lock'],
            command=command,
            object=abi_obj.relative_to(root).as_posix(),
            sha256=sha(abi_obj.read_bytes()),
            log=abi_log.relative_to(root).as_posix(),
            log_sha256=sha(abi_log.read_bytes()),
        )
        validate_abi_check(root, proof)
        manifest['runtime_abi'] = proof

    toolchain(root)
    if manifest['inputs'] != input_hashes(root):
        raise ValueError('Inputs changed during compilation')
    write_json(directory/'build.json', manifest)
    print('Build manifest:', directory/'build.json')
    return directory/'build.json'


def json_read(path):
    import json
    return json.loads(path.read_text(encoding='utf-8'))
