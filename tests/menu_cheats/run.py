"""Test the cheat code poll through the page key handler."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CheatOracle, CANDIDATE


if __name__ == '__main__':
    oracle = CheatOracle(ROOT)
    run('menu-cheats-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_ProcessPageKey', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_menuAvailableCarCount = 11;', '11', '10')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
