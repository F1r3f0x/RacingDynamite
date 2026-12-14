"""Check Menu_RefreshWidgetSprite through Menu_TransitionPage."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import WidgetOracle, CANDIDATE


if __name__ == '__main__':
    oracle = WidgetOracle(ROOT)
    run('menu-widget-refresh-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_TransitionPage', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('slot = selected ^ 1u;', '^ 1u', '^ 0u')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
