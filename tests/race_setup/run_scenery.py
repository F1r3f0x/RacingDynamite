"""Compare Race_InitSceneryObjects and exercise the stage-three scene."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from setup_cases import Setup, CANDIDATE, SCENERY
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Setup(ROOT, SCENERY)
    run('race-scenery-create-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_LoadStage3', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_SceneryParticles[i].type = 0;',
                      '= 0', '= 1')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings,
        runtime=oracle.runtime)
