"""Check Math3d_QuantizeRGBToPalette through Gfx_BakeResourceLightmaps."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import PixelOracle, CANDIDATE


if __name__ == '__main__':
    oracle = PixelOracle(ROOT, 'quantize')
    run('lightmap-quantize-v1', 'decomp/src/math3d.c', 'decomp/src/graphics_resources.c',
        '_Gfx_BakeResourceLightmaps', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('dst[x] = table_32k[(red << 10) | (green << 5) | blue];', 'red << 10', 'red << 9')},
        emulated_entry=CANDIDATE)
