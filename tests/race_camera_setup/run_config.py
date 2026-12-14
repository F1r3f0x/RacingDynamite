"""Compare chase camera setup and check the linked stage-two loader."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from camera import Config, CANDIDATE
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Config(ROOT)
    run('race-vehicle-config-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_LoadStage2', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('RACE_CONFIG(i)->distance54 = 400;',
                      '400', '401')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
