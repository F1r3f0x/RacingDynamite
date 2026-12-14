"""Check bitmap text through the debug coordinates overlay."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import HudOracle, CANDIDATE


if __name__ == '__main__':
    run('hud-text-v1', 'decomp/src/menu.c', 'decomp/src/race.c',
        '_Race_DrawDebugCoords', Path(__file__).with_name('caller.c'), HudOracle(ROOT),
        {'negative': ('if (color) out[col] = (uint8_t)(color + color_offset);', '+', '-')},
        emulated_entry=CANDIDATE)
