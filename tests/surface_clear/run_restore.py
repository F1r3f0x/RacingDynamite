"""Replay native surface restoration through the installed game dispatch."""

from functools import partial
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from dispatch import check_dispatch
import port_leaf_contract as leaf
from restore import CANDIDATE, DATA, RestoreOracle


if __name__ == '__main__':
    owner = 'decomp/src/surface.c'
    verify = partial(check_dispatch, wrapper_name='_Gfx_SurfaceRestoreDispatch',
                     wrapper_object='surface.obj', slot_name='_g_surfaceRestore', opcode=b'\xFF\x25')
    with patch.object(leaf, 'check_linked_call', verify):
        leaf.run('surface-restore-v1', owner, owner, '_Gfx_InstallSurfaceDispatch',
                 Path(__file__).with_name('restore.c'), RestoreOracle(ROOT),
                 {'negative': ('if (record->active != 1)', 'record->active != 1', 'record->active == 0')},
                 emulated_entry=CANDIDATE, data_targets=DATA)
