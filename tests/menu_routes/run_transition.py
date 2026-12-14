"""Check Menu_TransitionPage through Menu_InitVehiclePreview."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import TransitionOracle, CANDIDATE


if __name__ == '__main__':
    oracle = TransitionOracle(ROOT)
    run('menu-route-transition-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_InitVehiclePreview', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('STATE.page_changed = 1;', '= 1', '= 2')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
