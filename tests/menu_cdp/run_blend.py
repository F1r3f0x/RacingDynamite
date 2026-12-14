"""Exercise Color_BlendPalette through the menu's CDP fade."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from blend import BlendOracle, CANDIDATE


if __name__ == '__main__':
    run('menu-cdp-blend-v1', 'decomp/src/color.c', 'decomp/src/menu.c',
        '_Menu_Tick', Path(__file__).with_name('palette.c'), BlendOracle(ROOT),
        {'negative': ('out[i] = (uint8_t)(from[i] + product / 256);', '/ 256', '/ 128')},
        emulated_entry=CANDIDATE)
