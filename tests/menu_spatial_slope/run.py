"""Check Menu_Div16 through Menu_EmitSpatialTreeNodeTriangles."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import SlopeOracle, CANDIDATE


if __name__ == '__main__':
    oracle = SlopeOracle(ROOT)
    run('menu-spatial-slope-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_EmitSpatialTreeNodeTriangles', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('fraction <<= 1;', '<<= 1', '<<= 2')},
        emulated_entry=CANDIDATE)
