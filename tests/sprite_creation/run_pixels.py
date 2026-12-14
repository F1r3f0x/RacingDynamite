"""Run the pixel copier with the descriptor constructor."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, PixelOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('sprite-pixels-v1', owner, owner, '_Gfx_CreateSpriteDescriptor',
        Path(__file__).with_name('caller.c'), PixelOracle(ROOT),
        {'negative': ('from += src->stride;', 'src', 'dst')}, emulated_entry=CANDIDATE)
