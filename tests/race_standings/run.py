"""Check the result-screen hotkey and the race standings it publishes."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import StandingOracle, CANDIDATE


if __name__ == '__main__':
    oracle = StandingOracle(ROOT)
    run('race-standings-v1', 'decomp/src/race.c', 'decomp/src/input.c',
        '_Input_ProcessRaceHotkeys', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('if (scores[i] < scores[i + 1]) {', '<', '<=')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings)
