"""Check Mem_DestroyPool through Menu_DestroyPool."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import DestroyOracle, CANDIDATE


if __name__ == '__main__':
    oracle = DestroyOracle(ROOT)
    run('pool-destroy-v1', 'decomp/src/mem.c', 'decomp/src/menu.c',
        '_Menu_DestroyPool', Path(__file__).with_name('destroy.c'), oracle,
        {'negative': ('g_memPools[pool_id] = NULL;', 'pool_id', '0')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
