"""Replay Menu_TestSpatialNegativeDZ and its native caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from scan import ScanOracle, CANDIDATE


if __name__ == '__main__':
    oracle = ScanOracle(ROOT, positive=False)
    run('menu-raycast-negative-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_RaycastSpatialGrid', ROOT / 'tests/menu_spatial_height/caller.c', oracle,
        {'negative': ('if ((int32_t)((uint32_t)edge + node->origin_x) >= x)', '>=', '>')},
        emulated_entry=CANDIDATE)
