"""Replay Menu_TestTriangleInBounds through Menu_CountMatchingTriangles."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import BOUNDS, CALLS, CANDIDATE, MenuOracle


if __name__ == '__main__':
    owner = 'decomp/src/menu.c'
    run('menu-bounds-v1', owner, owner, '_Menu_CountMatchingTriangles',
        Path(__file__).with_name('caller.c'), MenuOracle(ROOT, BOUNDS),
        {'negative': ('for (vertex = 0; vertex < 3; ++vertex)', '3', '2')},
        emulated_entry=CANDIDATE, targets=CALLS[BOUNDS])
