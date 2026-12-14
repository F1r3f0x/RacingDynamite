"""Forward the menu dimensions even when the table initializer rejects them."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from table_init.contract import CANDIDATE
from setup_tables import Initializer


if __name__ == '__main__':
    oracle = Initializer(ROOT, '_Menu_InitRasterizer')
    run('menu-raster-bridge-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_InitMenuData', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('Lisa_InitRasterizerTables(width, height, mode);', 'width, height', 'height, width')},
        emulated_entry=CANDIDATE, targets=oracle.targets)
