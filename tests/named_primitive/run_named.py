"""Replay Gfx_NamedPrimitiveOpNative through Gfx_TickNamedPrimitivePrefix."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CALLS, CANDIDATE, DATA, NAMED, NamedOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('named-primitive-v1', owner, owner, '_Gfx_TickNamedPrimitivePrefix',
        Path(__file__).with_name('caller.c'), NamedOracle(ROOT, NAMED),
        {'negative': ('table->opaque_prefix[0] = (uint32_t)id;', '(uint32_t)id', '(uint32_t)id + 1u')},
        emulated_entry=CANDIDATE, targets=CALLS[NAMED], data_targets=DATA[NAMED])
