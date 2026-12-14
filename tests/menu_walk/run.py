"""Compare Menu_DrawBackground through the pause menu."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import WalkOracle, CANDIDATE


if __name__ == '__main__':
    oracle = WalkOracle(ROOT)
    run('menu-walk-v1', 'decomp/src/menu.c', 'decomp/src/race.c',
        '_Race_DrawPauseMenu', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_menuDrawPitch = pitch;', 'pitch', 'pitch + 1')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
