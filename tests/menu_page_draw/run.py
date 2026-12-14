"""Test the widget page walk through the background renderer."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import PageOracle, CANDIDATE


if __name__ == '__main__':
    oracle = PageOracle(ROOT)
    run('menu-page-draw-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_DrawPageBackground', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('uint32_t overlay = slot + 2u * distance + 2u;', '+ 2u;', '+ 1u;')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
