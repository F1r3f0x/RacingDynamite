"""Run build gates with the locked renderer runtime in a private mount namespace.

This restores build dependencies, not executable bytes. The host installation and
the compiler lock remain unchanged. Prepare the shared runtime from authenticated
package files; this launcher never downloads, installs or updates packages.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def verify_loaded(output, expected):
    """Authenticate actual loader resolutions, including SONAME symlinks."""
    paths = re.findall(r'(?:=>\s+)?(/\S+)\s+\(0x[0-9a-f]+\)', output)
    loaded = {digest(path) for path in paths}
    if loaded != set(expected.values()):
        raise ValueError('Renderer loader resolved missing, modified or foreign runtime files')


def verify_runtime(root=ROOT):
    lock = json.loads((root / 'decomp/toolchain.lock.json').read_text())['renderer_fragments']
    if lock['host_platform'] != sys.platform:
        raise ValueError('Renderer runtime requires its authenticated host')
    for path, expected in lock['runtime_files'].items():
        if digest(path) != expected:
            raise ValueError('Renderer runtime hash differs: ' + path)
    loaders = [p for p in lock['runtime_files'] if Path(p).name == 'ld-linux-x86-64.so.2']
    if len(loaders) != 1:
        raise ValueError('Renderer runtime requires one locked ELF loader')
    for item in lock['tools'].values():
        if digest(item['path']) != item['sha256']:
            raise ValueError('Renderer tool hash differs: ' + item['path'])
        output = subprocess.check_output([loaders[0], '--list', item['path']], text=True)
        verify_loaded(output, lock['runtime_files'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--runtime', type=Path,
                        default=ROOT.parent / 'runtime/renderer-binutils-2.47')
    parser.add_argument('--verify-inside', action='store_true', help=argparse.SUPPRESS)
    parser.add_argument('command', nargs=argparse.REMAINDER)
    args = parser.parse_args()
    command = args.command[1:] if args.command[:1] == ['--'] else args.command
    if not command:
        parser.error('Supply a foreground command after --')
    environment = dict(os.environ)
    for key in ('LD_PRELOAD', 'LD_LIBRARY_PATH', 'LD_AUDIT'):
        environment.pop(key, None)
    if args.verify_inside:
        verify_runtime()
        environment['IGNITION_PINNED_RENDERER'] = '1'
        os.execvpe(command[0], command, environment)
    bwrap = shutil.which('bwrap')
    library_dir = args.runtime.resolve() / 'usr/lib'
    if bwrap is None or not library_dir.is_dir():
        parser.error('Requires bubblewrap and the prepared shared renderer runtime')
    # The last overlay source has precedence. Its immutable library files and
    # SONAME symlinks override the host only for this foreground process tree.
    invocation = [bwrap, '--die-with-parent', '--bind', '/', '/', '--dev-bind', '/dev', '/dev',
                  '--overlay-src', '/usr/lib', '--overlay-src', str(library_dir),
                  '--ro-overlay', '/usr/lib', '--', sys.executable,
                  str(Path(__file__).resolve()), '--verify-inside', '--', *command]
    os.execvpe(bwrap, invocation, environment)


if __name__ == '__main__':
    main()
