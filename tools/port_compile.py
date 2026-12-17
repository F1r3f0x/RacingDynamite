"""Parallel pinned VC4.2 candidate builds of complete production translation units."""
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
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


def _prune_obj_cache(cache_dir, max_entries=200):
    objs = sorted(cache_dir.glob('*.obj'), key=lambda p: p.stat().st_mtime)
    while len(objs) > max_entries:
        old = objs.pop(0)
        for suffix in ('.obj', '.log', '.json'):
            old.with_suffix(suffix).unlink(missing_ok=True)


def compile_units_parallel(root=ROOT, sources=None, *, workers=None, env_override=None,
                           build_id=None, cache_dir=None, force_sources=()):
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
    directory = root/'build/matching'/(build_id or uuid.uuid4().hex)
    directory.mkdir(parents=True, exist_ok=True)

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

    compiled = {}
    to_compile = list(sources)
    unit_keys = {}
    cache_path = Path(cache_dir) if cache_dir is not None else None
    force_set = set(force_sources)
    if cache_path is not None:
        header_inputs = [(k, v) for k, v in sorted(manifest['inputs'].items())
                         if k.startswith('decomp/') and Path(k).suffix in ('.h', '.inc')]
        common_payload = json.dumps(dict(
            toolchain_lock=manifest['toolchain_lock'],
            flags=config['flags'],
            host=manifest['host'],
            root=str(root.resolve()),
            compiler=str(compiler.resolve()),
            headers=header_inputs,
        ), sort_keys=True).encode()
        common_key = hashlib.sha256(common_payload).hexdigest()
        to_compile = []
        for source in sources:
            ukey = hashlib.sha256(
                f"{common_key}|{source}|{processors.get(source, '')}|{manifest['inputs'][source]}".encode()
            ).hexdigest()
            unit_keys[source] = ukey
            cached_obj = cache_path / f'{ukey}.obj'
            cached_meta = cache_path / f'{ukey}.json'
            if source not in force_set and cached_obj.is_file() and cached_meta.is_file():
                try:
                    meta = json.loads(cached_meta.read_bytes())
                    dest_obj = directory / (Path(source).stem + '.obj')
                    dest_log = directory / (Path(source).stem + '.log')
                    expected_tail = ['/Fo' + windows_path(dest_obj), windows_path((root / source).resolve())]
                    if (meta.get('exit_code') == 0 and meta.get('sha256')
                            and meta.get('object') == dest_obj.relative_to(root).as_posix()
                            and meta.get('command', [])[-2:] == expected_tail):
                        shutil.copyfile(cached_obj, dest_obj)
                        if sha(dest_obj.read_bytes()) == meta['sha256']:
                            cached_log = cache_path / f'{ukey}.log'
                            if cached_log.is_file():
                                shutil.copyfile(cached_log, dest_log)
                            else:
                                dest_log.write_bytes(b'')
                            compiled[source] = meta
                            continue
                except (OSError, ValueError, KeyError):
                    pass
            to_compile.append(source)

    if cache_path is not None:
        print(f'Compile cache: {len(sources) - len(to_compile)} cached, {len(to_compile)} compiled', flush=True)

    if workers is None:
        if os.environ.get('RACING_BUILD_SCRATCH') and len(to_compile) > 1:
            from port_behavior import default_replay_workers
            workers = default_replay_workers()
        else:
            workers = 1
    from port_behavior import MAX_REPLAY_WORKERS
    if not 1 <= workers <= MAX_REPLAY_WORKERS:
        raise ValueError(f'Use 1 to {MAX_REPLAY_WORKERS} compile workers')
    workers = min(workers, max(1, len(to_compile)))

    if to_compile:
        if workers <= 1 or os.name == 'nt' or not os.environ.get('RACING_BUILD_SCRATCH'):
            for source in to_compile:
                item = _compile_one(root, directory, compiler, prefix, config['flags'], processors, source, base_env)
                compiled[source] = item
                print(('COMPILED ' if item['sha256'] else 'BLOCKED ') + source, flush=True)
        else:
            from port_behavior import replay_environment

            pending = SimpleQueue()
            for source in sorted(to_compile, key=lambda s: -(root/s).stat().st_size):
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

    if cache_path is not None and to_compile:
        cache_path.mkdir(parents=True, exist_ok=True)
        for source in to_compile:
            item = compiled[source]
            if item['exit_code'] == 0 and item['sha256']:
                ukey = unit_keys[source]
                tmp_obj = cache_path / f'.tmp-{uuid.uuid4().hex}.obj'
                shutil.copyfile(root / item['object'], tmp_obj)
                tmp_obj.replace(cache_path / f'{ukey}.obj')
                log_src = root / item['log']
                if log_src.is_file():
                    tmp_log = cache_path / f'.tmp-{uuid.uuid4().hex}.log'
                    shutil.copyfile(log_src, tmp_log)
                    tmp_log.replace(cache_path / f'{ukey}.log')
                tmp_meta = cache_path / f'.tmp-{uuid.uuid4().hex}.json'
                tmp_meta.write_text(json.dumps(item, sort_keys=True), encoding='utf-8')
                tmp_meta.replace(cache_path / f'{ukey}.json')
        _prune_obj_cache(cache_path)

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
