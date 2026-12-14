"""Replay Gfx_ReleaseSpritePackingStorage through Gfx_SpriteImageOpNative."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import RELEASE, CALLS, CANDIDATE, DATA, PackingOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('sprite-release-v1', owner, owner, '_Gfx_SpriteImageOpNative',
        Path(__file__).with_name('caller.c'), PackingOracle(ROOT, RELEASE),
        {'negative': ('else g_spritePackingBuckets[image->height] = following;', 'image->height', 'image->height + 1')},
        emulated_entry=CANDIDATE, targets=CALLS[RELEASE],
        data_targets=DATA)
