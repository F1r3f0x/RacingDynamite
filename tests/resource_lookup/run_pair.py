"""Verify the two name-table scans and the hashed name caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CANDIDATE, PairOracle
from port_leaf_contract import run


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    publish = '*(volatile uint32_t *)found_index = index;'
    run('name-pair-lookup-v1', owner, owner, '_Gfx_FindNamedResource',
        Path(__file__).with_name('pair.c'), PairOracle(ROOT),
        {'negative': ('index = 0;', '= 0', '= 2'),
         'early': (publish, publish, 'key = pair[1]; ' + publish + ' return (int32_t)key;')},
        emulated_entry=CANDIDATE)
