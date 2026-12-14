"""Check insertion through recursive rehashing."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, INSERT, INSERT_CALLS, PairOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('name-pair-insert-v1', owner, owner, '_Gfx_GrowNamePairs', Path(__file__).with_name('caller.c'),
        PairOracle(ROOT, INSERT),
        {'negative': ('pairs[index * 2u + 1u] = (uint32_t)id;', '= (uint32_t)id', '= (uint32_t)id + 1u')},
        emulated_entry=CANDIDATE, targets=INSERT_CALLS)
