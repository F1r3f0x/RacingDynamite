"""Compare Race_InitTrackSegments and exercise it with a native track pool."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from loading import LoadOracle, CANDIDATE, SEGMENTS
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = LoadOracle(ROOT, SEGMENTS)
    run('race-stage-segments-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_LoadStage2', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('packed = placement[5u * i + 2] & 0xfffu;',
                      '0xfffu', '0xffu')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
