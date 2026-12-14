"""Check Mem_Calloc through Race_InitTrackSegments."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CallocOracle, CANDIDATE


if __name__ == '__main__':
    oracle = CallocOracle(ROOT)
    run('pool-calloc-v1', 'decomp/src/mem.c', 'decomp/src/race.c',
        '_Race_InitTrackSegments', Path(__file__).with_name('calloc.c'), oracle,
        {'negative': ('void *allocation = Mem_Alloc(pool_id, byte_count);', 'pool_id', '0')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
