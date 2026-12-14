"""Replay surface shutdown through the installed game dispatch."""

from functools import partial
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from dispatch import check_dispatch
import port_leaf_contract as leaf
from shutdown import CANDIDATE, DATA, ShutdownOracle


if __name__ == '__main__':
    owner = 'decomp/src/surface.c'
    verify = partial(check_dispatch, wrapper_name='_Gfx_Shutdown',
                     wrapper_object='graphics_dispatch.obj', slot_name='_g_surfaceShutdown', opcode=b'\xFF\x15')
    with patch.object(leaf, 'check_linked_call', verify):
        leaf.run('surface-shutdown-v1', owner, owner, '_Gfx_InstallSurfaceDispatch',
                 Path(__file__).with_name('shutdown.c'), ShutdownOracle(ROOT),
                 {'negative': ('if (bank < 2 && g_nativeFullscreen != 0)', 'bank < 2', 'bank < 3')},
                 emulated_entry=CANDIDATE, data_targets=DATA)
