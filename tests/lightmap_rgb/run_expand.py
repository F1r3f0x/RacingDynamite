"""Check Math3d_ExpandPaletteToRGB through Gfx_BakeResourceLightmaps."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import PixelOracle, CANDIDATE


if __name__ == '__main__':
    oracle = PixelOracle(ROOT, 'expand')
    run('lightmap-expand-v1', 'decomp/src/math3d.c', 'decomp/src/graphics_resources.c',
        '_Gfx_BakeResourceLightmaps', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('pixel[1] = color[1];', 'color[1]', 'color[2]')},
        emulated_entry=CANDIDATE)
