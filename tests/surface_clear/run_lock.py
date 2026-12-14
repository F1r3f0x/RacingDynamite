"""Replay DirectDraw lock through the production surface clear caller."""

from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from dispatch import check_dispatch
from lock import CANDIDATE, LockOracle
from matching_core import Coff
import port_leaf_contract as leaf

OWNER = 'decomp/src/surface.c'
CLEAR = '_Gfx_SurfaceClearNative'


def check_clear_call(image, map_path, function, caller_obj, caller_symbol, symbol,
                     targets, data_targets, runtime):
    result = direct_call(image, map_path, function, caller_obj, caller_symbol, symbol,
                         targets, data_targets, runtime)
    dispatch = check_dispatch(
        image, map_path, Coff(caller_obj).function(CLEAR), caller_obj,
        '_Gfx_InstallSurfaceDispatch', CLEAR,
        {'_Gfx_SurfaceLockNative': 0, '_Gfx_SurfaceUnlockNative': 0}, {}, {},
        wrapper_name='_Gfx_ClearSurfaceNative', wrapper_object='graphics_dispatch.obj',
        slot_name='_g_surfaceClear', opcode=b'\xFF\x15')
    return dict(result, clear_dispatch=dispatch)


direct_call = leaf.check_linked_call


if __name__ == '__main__':
    with patch.object(leaf, 'check_linked_call', check_clear_call):
        leaf.run('surface-lock-v1', OWNER, OWNER, CLEAR, Path(__file__).with_name('caller.c'),
                 LockOracle(ROOT),
                 {'negative': ('else if (mode == 3) flags = DDLOCK_WAIT | DDLOCK_WRITEONLY;',
                               'DDLOCK_WRITEONLY', 'DDLOCK_READONLY')}, emulated_entry=CANDIDATE)
