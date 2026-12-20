"""Replay the race teardown's separate group cleanup."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CALLS, CANDIDATE, DATA, CleanupOracle
from port_leaf_contract import run


if __name__ == '__main__':
    run('menu-clear-items-alt-v1', 'decomp/src/menu.c', 'decomp/src/race_teardown.c',
        '_Race_Teardown', Path(__file__).with_name('caller.c'), CleanupOracle(ROOT),
        {'negative': ('g_menuGroupCount = 0;', '0', 'g_menuGroupCount & 1')},
        emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA)
