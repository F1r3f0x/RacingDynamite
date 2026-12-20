"""Run the point-particle integrator via the production frame gateway."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from point import PointOracle, CANDIDATE


if __name__ == '__main__':
    oracle = PointOracle(ROOT)
    run('race-point-particle-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_UpdateSceneryParticles', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('p->field_24 = (int32_t)((uint32_t)size + growth);', '+ growth', '- growth')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings,
        runtime=oracle.runtime)
