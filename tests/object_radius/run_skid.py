"""Exercise skid setup through the scenery initializer."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from skid import SkidOracle, CANDIDATE


if __name__ == '__main__':
    oracle = SkidOracle(ROOT)
    run('race-skid-objects-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_InitSceneryObjects', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_skidObjectCursor = 0;', '0;', '1;')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
