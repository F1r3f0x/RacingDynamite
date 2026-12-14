"""Compare Race_InitTransparencyTable and exercise it with a native track pool."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from loading import LoadOracle, CANDIDATE, LUT
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = LoadOracle(ROOT, LUT)
    run('race-stage-transparency-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_LoadStage2', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('RACE_LIVE_ALLOCATION_BYTES = (int32_t)((uint32_t)RACE_LIVE_ALLOCATION_BYTES + 0x20000u);',
                      '0x20000u', '0x10000u')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
