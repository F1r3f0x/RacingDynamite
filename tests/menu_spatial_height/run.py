"""Check Menu_ComputeSpatialTriangleHeight through Menu_RaycastSpatialGrid."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import HeightOracle, CANDIDATE


if __name__ == '__main__':
    oracle = HeightOracle(ROOT)
    run('menu-spatial-height-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_RaycastSpatialGrid', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('return (int32_t)((uint32_t)translation + (int32_t)sum / -3);', '/ -3', '/ 3')},
        emulated_entry=CANDIDATE)
