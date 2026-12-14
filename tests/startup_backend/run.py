"""Replay backend selection and the native Mem_InitSystem caller."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import BackendOracle, CANDIDATE, TARGETS
from port_leaf_contract import run


if __name__ == '__main__':
    installs = 'Gfx_InstallSurfaceDispatch(); Gfx_InstallSpriteDispatch();'
    run('startup-backend-v1', 'decomp/src/graphics_dispatch.c', 'decomp/src/mem.c',
        '_Mem_InitSystem', Path(__file__).with_name('caller.c'), BackendOracle(ROOT),
        {'negative': ('if (backend != 0)', 'backend != 0', 'backend != 1'),
         'swapped': (installs, installs, 'Gfx_InstallSpriteDispatch(); Gfx_InstallSurfaceDispatch();')},
        emulated_entry=CANDIDATE, targets=TARGETS)
