"""Replay native surface clearing through the installed game dispatch."""

from functools import partial
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CANDIDATE, ClearOracle, TARGETS
from dispatch import check_dispatch
import port_leaf_contract as leaf

INSTALLER = '_Gfx_InstallSurfaceDispatch'


if __name__ == '__main__':
    owner = 'decomp/src/surface.c'
    # This contract uses an installed function pointer at the caller boundary.
    verify = partial(check_dispatch, wrapper_name='_Gfx_ClearSurfaceNative',
                     wrapper_object='graphics_dispatch.obj', slot_name='_g_surfaceClear', opcode=b'\xFF\x15')
    with patch.object(leaf, 'check_linked_call', verify):
        leaf.run('surface-clear-v1', owner, owner, INSTALLER, Path(__file__).with_name('caller.c'),
                 ClearOracle(ROOT), {'negative': ('*(volatile uint32_t *)(pixels + index * 4u) = 0;',
                                                   'index * 4u', 'index')},
                 emulated_entry=CANDIDATE, targets=TARGETS)
