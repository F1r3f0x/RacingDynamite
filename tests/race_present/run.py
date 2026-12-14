"""Exercise the real loading caller and the installed copy and present slots."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import PresentOracle, CANDIDATE


if __name__ == '__main__':
    oracle = PresentOracle(ROOT)
    run('race-present-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_DrawLoadingProgress', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('int primary = g_raceViewportMode4949C4 == 1;', '1', '0')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
