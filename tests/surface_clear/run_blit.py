"""Replay surface blit through the installed game dispatch."""

from functools import partial
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from blit import BlitOracle, CANDIDATE
from dispatch import check_dispatch
import port_leaf_contract as leaf


if __name__ == '__main__':
    owner = 'decomp/src/surface.c'
    verify = partial(check_dispatch, wrapper_name='_Gfx_SurfaceBlitDispatch',
                     wrapper_object='surface.obj', slot_name='_g_surfaceBlit', opcode=b'\xFF\x15')
    with patch.object(leaf, 'check_linked_call', verify):
        leaf.run('surface-blit-v1', owner, owner, '_Gfx_InstallSurfaceDispatch',
                 Path(__file__).with_name('blit.c'), BlitOracle(ROOT),
                 {'negative': ('return receiver->lpVtbl->BltFast(receiver, (DWORD)destination_x, '
                               '(DWORD)destination_y, image, (LPRECT)&rectangle, DDBLTFAST_WAIT) == DD_OK;',
                               'DDBLTFAST_WAIT', '0')},
                 emulated_entry=CANDIDATE)
