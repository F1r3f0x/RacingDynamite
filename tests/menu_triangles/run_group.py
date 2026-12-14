"""Replay Menu_CountGroupItems through Menu_AddItemGroup."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import GROUP, CALLS, CANDIDATE, GROUP_DATA, MenuOracle


if __name__ == '__main__':
    owner = 'decomp/src/menu.c'
    run('menu-group-v1', owner, owner, '_Menu_AddItemGroup',
        Path(__file__).with_name('caller.c'), MenuOracle(ROOT, GROUP),
        {'negative': ('return count;', 'count', 'count + 32')},
        emulated_entry=CANDIDATE, targets=CALLS[GROUP], data_targets=GROUP_DATA)
