"""Replay Menu_ClearItemGroups through the track model placement loop."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CLEAR, CALLS, CANDIDATE, DATA, GroupOracle


if __name__ == '__main__':
    run('menu-clear-items-v1', 'decomp/src/menu.c', 'decomp/src/track_placements.c',
        '_Race_InitTrackModelGroups', Path(__file__).with_name('caller.c'), GroupOracle(ROOT, CLEAR),
        {'negative': ('g_menuGroupCount = 0;', '0', 'g_menuGroupCount & 1')},
        emulated_entry=CANDIDATE, targets=CALLS[CLEAR], data_targets=DATA[CLEAR])
