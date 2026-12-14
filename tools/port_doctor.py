"""Check the private Linux qualification environment before invoking VC4.2."""
import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

from build_link_host import verified_host
from matching_build import ROOT, toolchain
from run_pinned_renderer import verify_runtime


def prerequisites(root, original):
    missing = [name for name in ('git', 'wine', 'wineserver') if not shutil.which(name)]
    missing += [name for name in ('pefile', 'capstone', 'unicorn') if not importlib.util.find_spec(name)]
    if sys.version_info < (3, 13):
        missing.append('Python 3.13+')
    if not (os.environ.get('DISPLAY') or os.environ.get('WAYLAND_DISPLAY')):
        missing.append('graphical Wine session')
    if not os.environ.get('IGNITION_MATCH_WINEPREFIX'):
        missing.append('IGNITION_MATCH_WINEPREFIX')
    scratch = os.environ.get('RACING_BUILD_SCRATCH')
    if not scratch or not Path(scratch).is_dir():
        missing.append('workspace storage launcher')
    if missing:
        raise ValueError('Missing prerequisites: ' + ', '.join(missing))
    target = json.loads((root/'decomp/target.json').read_bytes())
    if hashlib.sha256(original.read_bytes()).hexdigest() != target['sha256'].lower():
        raise ValueError('Original Windows executable differs from decomp/target.json')
    compiler = toolchain(root)
    verified_host(root, compiler)
    verify_runtime(root)
    print('Verified original, VC4.2, link host and renderer. Wine and display settings present.', flush=True)


def main():
    argparse.ArgumentParser(description=__doc__).parse_args()
    if not os.environ.get('IGNITION_PINNED_RENDERER') and (ROOT.parent/'runtime/renderer-binutils-2.47').is_dir():
        return subprocess.call([sys.executable, str(ROOT/'tools/run_pinned_renderer.py'),
                                '--', sys.executable, str(Path(__file__).resolve())])
    target = json.loads((ROOT/'decomp/target.json').read_bytes())
    prerequisites(ROOT, Path(os.environ.get('IGNITION_ORIGINAL', ROOT/target['binary'])))
    hooks = subprocess.run(['git', 'config', '--get', 'core.hooksPath'], cwd=ROOT,
                           capture_output=True, text=True)
    if hooks.stdout.strip() != '.githooks' or not os.access(ROOT/'.githooks/pre-commit', os.X_OK):
        raise ValueError('Install the executable hook with tools/workflow.py install-hooks')
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        sys.exit(f'Qualification preflight failed: {error}')
