"""Build the pinned Linux execution host for the unmodified Win32 primary linker."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PATCH = 'tools/link_host/wibo-drive.patch'
HEAP_PATCH = 'tools/link_host/wibo-heap.patch'


def lock(root):
    return json.loads((root / 'decomp/toolchain.lock.json').read_text())['linux_link_host']


def default_path(compiler):
    return compiler.parent.parent / 'runtime' / 'ignition-link-host' / 'wibo'


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verified_host(root, compiler):
    recipe = lock(root)
    runner = default_path(compiler)
    if not runner.is_file() or digest(runner) != recipe['executable_sha256']:
        raise ValueError('Missing or modified Linux LINK execution host. Run tools/build_link_host.py')
    return runner, recipe


def build(source, directory, patch, heap_patch, recipe, jobs):
    if platform.system() != 'Linux' or platform.machine() != 'x86_64':
        raise ValueError('The pinned linker host build requires Linux x86_64')
    if digest(patch) != recipe['drive_patch_sha256']:
        raise ValueError('The linker host drive-mapping source differs from the lock')
    if digest(heap_patch) != recipe['heap_patch_sha256']:
        raise ValueError('The linker host deterministic-heap source differs from the lock')
    subprocess.run(['git', 'init', '--quiet', str(source)], check=True)
    subprocess.run(['git', 'fetch', '--quiet', '--depth=1', recipe['repository'],
                    recipe['revision']], cwd=source, check=True)
    subprocess.run(['git', 'checkout', '--quiet', '--detach', 'FETCH_HEAD'], cwd=source, check=True)
    actual = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=source, text=True).strip()
    if actual != recipe['revision']:
        raise ValueError('The linker host source revision differs')
    subprocess.run(['git', 'apply', '--unidiff-zero', str(patch)], cwd=source, check=True)
    subprocess.run(['git', 'apply', '--unidiff-zero', str(heap_patch)], cwd=source, check=True)

    # Keep source paths in diagnostics independent of the build directory.
    prefix_map = '-ffile-prefix-map=' + str(source.parent) + '=/wibo-build'
    env = os.environ.copy()
    # Mimalloc includes its compilation date and time in diagnostic output.
    env.update(SOURCE_DATE_EPOCH=subprocess.check_output(
        ['git', 'show', '-s', '--format=%ct', 'HEAD'], cwd=source, text=True).strip(),
        LC_ALL='C', TZ='UTC', PYTHONHASHSEED='0')
    for key in ('CC', 'CXX', 'CFLAGS', 'CXXFLAGS', 'LDFLAGS'):
        env.pop(key, None)
    subprocess.run(['cmake', '-S', str(source), '-B', str(directory), '-G', 'Ninja',
                    '-DCMAKE_BUILD_TYPE=Release', '-DCMAKE_C_COMPILER=gcc',
                    '-DCMAKE_CXX_COMPILER=g++', '-DCMAKE_ASM_COMPILER=gcc',
                    '-DCMAKE_C_FLAGS=' + prefix_map, '-DCMAKE_CXX_FLAGS=' + prefix_map,
                    '-DWIBO_VERSION=' + recipe['version'], '-DWIBO_ENABLE_FIXTURE_TESTS=OFF',
                    '-DWIBO_ENABLE_LIBURING=OFF', '-DWIBO_ENABLE_LTO=OFF',
                    '-DMI_OVERRIDE=OFF'], env=env, check=True)
    subprocess.run(['cmake', '--build', str(directory), '--parallel', str(jobs)],
                   env=env, check=True)
    return directory / 'wibo'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, help='Destination for the verified host executable')
    parser.add_argument('--jobs', type=int, default=4)
    args = parser.parse_args()
    from matching_build import toolchain
    destination = (args.output or default_path(toolchain())).resolve()
    if args.jobs < 1:
        parser.error('--jobs must be positive')
    recipe = lock(ROOT)
    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=destination.parent) as temporary:
        work = Path(temporary)
        runner = build(work / 'source', work / 'build', ROOT / PATCH,
                       ROOT / HEAP_PATCH, recipe, args.jobs)
        if digest(runner) != recipe['executable_sha256']:
            raise ValueError('Built linker host differs from pinned executable; check the documented host build environment')
        subprocess.run([str(runner), '--version'], check=True)
        os.replace(runner, destination)
    print('Verified linker execution host:', destination)


if __name__ == '__main__':
    main()
