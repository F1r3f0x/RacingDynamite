"""Remove an expired particle via the production point integrator."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from visibility import VisibilityOracle, CANDIDATE


if __name__ == '__main__':
    oracle = VisibilityOracle(ROOT, hide=True)
    run('lisa-particle-hide-v1', 'decomp/src/lisa_object_visibility.c', 'decomp/src/race.c',
        '_Race_UpdatePointParticleType2', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('descriptor->runtime_state = 0;', '0;', '1;')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings)
