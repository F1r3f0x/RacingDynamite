"""Check Menu_PopulateSpatialGridCell through Menu_BuildSpatialGrid."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CellOracle, CANDIDATE


if __name__ == '__main__':
    oracle = CellOracle(ROOT)
    run('menu-spatial-cell-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_BuildSpatialGrid', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('out->positive_count = (uint16_t)(count + 1);', '+ 1', '+ 2')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings)
