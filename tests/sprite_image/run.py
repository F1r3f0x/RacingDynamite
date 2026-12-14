"""Replay the image table operation through the sprite handle caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CALLS, CANDIDATE, IMAGES, ImageOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('sprite-image-v1', owner, owner, '_Gfx_SpriteHandleOpNative',
        Path(__file__).with_name('caller.c'), ImageOracle(ROOT),
        {'negative': ('g_nativeNextImageId = next;', 'next', 'next + 1u'),
         'cached': ('Gfx_ReleaseSpritePackingStorage(g_nativeImageRecords[image_id]);',
                    'g_nativeImageRecords[image_id]', 'record'),
         'short': ('for (i = 0; i < 16; ++i)', '16', '15')},
        emulated_entry=CANDIDATE, targets=CALLS, data_targets={'_g_nativeImageControl': IMAGES})
