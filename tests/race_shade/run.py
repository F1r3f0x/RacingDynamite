"""Compare Race_ShadeBlit through both loading progress calls."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ShadeOracle, CANDIDATE


if __name__ == '__main__':
    run('race-shade-blit-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_DrawLoadingProgress', Path(__file__).with_name('caller.c'), ShadeOracle(ROOT),
        {'negative': ('*dst++ = shades[(source << 8) + background];', '8', '7')},
        emulated_entry=CANDIDATE)
