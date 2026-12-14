"""Check Menu_DrawBackgroundNode through Menu_DrawBackground."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import NodeOracle, CANDIDATE


if __name__ == '__main__':
    oracle = NodeOracle(ROOT)
    run('menu-node-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_DrawBackground', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('if (right >= -15 && right <= 15 && !top_right) bottom_right = 1;', 'top_right', 'bottom_right')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
