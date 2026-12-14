"""Run table growth and the tracked allocation caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CALLS, CANDIDATE, GrowthOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    publish = 'table->capacity = (int32_t)((uint32_t)table->capacity + INCREMENT);'
    run('gfx-table-growth-v1', owner, owner, '_Gfx_AllocTrackedBytes', Path(__file__).with_name('caller.c'),
        GrowthOracle(ROOT), {'negative': (publish, '+ INCREMENT', '+ 999u')},
        emulated_entry=CANDIDATE, targets=CALLS)
