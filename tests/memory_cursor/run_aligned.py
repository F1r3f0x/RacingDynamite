"""Replay the aligned graphics allocation and real sprite-page caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))

from contract import ALLOC_BYTES, CANDIDATE, AlignedOracle
from port_leaf_contract import run


if __name__ == '__main__':
    run('gfx-aligned-allocation-v1', 'decomp/src/graphics_resources.c',
        'decomp/src/graphics_resources.c', '_Gfx_AddSpritePackingPage',
        Path(__file__).with_name('aligned.c'), AlignedOracle(ROOT),
        {'negative': ('header += 4u;', '4u', '8u')},
        emulated_entry=CANDIDATE, targets={'_Gfx_AllocBytes': ALLOC_BYTES})
