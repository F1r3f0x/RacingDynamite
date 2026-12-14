"""Verify the live loading strip, x87 conversion and two shade passes."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from progress import ProgressOracle, CANDIDATE
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = ProgressOracle(ROOT)
    run('race-stage-progress-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_LoadStage2', Path(__file__).with_name('progress.c'), oracle,
        {'negative': ('product = (int32_t)(((uint32_t)text_width + 20u) * (uint32_t)progress);',
                      '20u', '40u')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings,
        runtime=oracle.runtime)
