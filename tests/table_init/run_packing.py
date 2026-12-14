"""Replay the sprite packing reset and its real primitive-state caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))

from contract import CANDIDATE, PACKING_DATA, PackingOracle
from port_leaf_contract import run


if __name__ == '__main__':
    mutation = ('for (bucket = 0; bucket < GFX_SPRITE_PACKING_BUCKET_COUNT; ++bucket)',
                'GFX_SPRITE_PACKING_BUCKET_COUNT', '(GFX_SPRITE_PACKING_BUCKET_COUNT - 1)')
    run('gfx-packing-reset-v1', 'decomp/src/graphics_resources.c', 'decomp/src/graphics_resources.c',
        '_Gfx_InitPrimitiveState', Path(__file__).with_name('packing.c'),
        PackingOracle(ROOT), {'negative': mutation}, emulated_entry=CANDIDATE, data_targets=PACKING_DATA)
