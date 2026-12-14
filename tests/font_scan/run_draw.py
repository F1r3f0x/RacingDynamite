"""Check Font_DrawText through Menu_DrawNotifications."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import DrawOracle, CANDIDATE


if __name__ == '__main__':
    oracle = DrawOracle(ROOT)
    run('font-draw-v1', 'decomp/src/font.c', 'decomp/src/menu.c',
        '_Menu_DrawNotifications', Path(__file__).with_name('draw.c'), oracle,
        {'negative': ('cursor = origin + (int32_t)(origin - cursor) / 2;', '2', '3')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings,
        targets=oracle.targets, runtime=oracle.runtime)
