"""Replay Menu_AddItemGroup through the track model placement loop."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ADD, CALLS, CANDIDATE, DATA, GroupOracle


if __name__ == '__main__':
    run('menu-add-items-v1', 'decomp/src/menu.c', 'decomp/src/track_placements.c',
        '_Race_InitTrackModelGroups', Path(__file__).with_name('caller.c'), GroupOracle(ROOT, ADD),
        {'negative': ('component = poly[10] & 0xffff0000u;', '0xffff0000u', '0xffffff00u')},
        emulated_entry=CANDIDATE, targets=CALLS[ADD], data_targets=DATA[ADD])
