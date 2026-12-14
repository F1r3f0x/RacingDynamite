"""Replay the palette square-table initializer and exact shading caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))

from contract import CANDIDATE, SQUARE_DATA, SquareOracle
from port_leaf_contract import run


if __name__ == '__main__':
    mutations = {
        'negative': ('mirror[-distance] = square;', '= square', '= 0'),
        'arithmetic_mirror': ('mirror[-distance] = square;', '= square', '= distance * distance'),
    }
    run('color-square-table-v1', 'decomp/src/color.c', 'decomp/src/color.c',
        '_Color_BuildShadingTableExact', Path(__file__).with_name('squares.c'),
        SquareOracle(ROOT), mutations, emulated_entry=CANDIDATE, data_targets=SQUARE_DATA)
