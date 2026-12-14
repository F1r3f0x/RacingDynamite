"""Replay kind 1 copying through the primitive descriptor dispatcher."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CALLS, CANDIDATE, KindOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('primitive-kind1-v1', owner, owner, '_Gfx_CopyPrimitiveDescriptor',
        Path(__file__).with_name('caller.c'), KindOracle(ROOT),
        {'negative': ('dst[i] = 0;', '0', '1'),
         'cached': ('for (i = 0; (int32_t)i < (int32_t)(words - input->count12); ++i)',
                    'input->count12', 'records')},
        emulated_entry=CANDIDATE, targets=CALLS)
