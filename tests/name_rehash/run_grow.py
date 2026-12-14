"""Check growth through the name-pair insertion caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, GROW, GROW_CALLS, PairOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('name-pair-grow-v1', owner, owner, '_Gfx_InsertNamePair', Path(__file__).with_name('caller.c'),
        PairOracle(ROOT, GROW),
        {'negative': ('table->opaque_prefix[0] *= 2u;', '*= 2u;', '*= 2u; table->opaque_prefix[1] = 0;')},
        emulated_entry=CANDIDATE, targets=GROW_CALLS)
