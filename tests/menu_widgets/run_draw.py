"""Check Menu_DrawWidgetElement through Menu_DrawPageWidgets."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import DrawOracle, CANDIDATE


if __name__ == '__main__':
    oracle = DrawOracle(ROOT)
    run('menu-widget-draw-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_DrawPageWidgets', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('x = (int32_t)(x * state->screen_width) / 3200;', '3200', '1600')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
