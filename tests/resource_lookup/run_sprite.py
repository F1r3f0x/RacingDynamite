"""Verify descriptor copy through the native sprite dispatch wrapper."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CANDIDATE, DATA, DescriptorOracle
from port_leaf_contract import run


if __name__ == '__main__':
    stores = 'destination[6] = 0; destination[7] = 0;'
    run('sprite-descriptor-copy-v1', 'decomp/src/graphics_resources.c', 'decomp/src/graphics_dispatch.c',
        '_Gfx_SpriteCopyDescriptorNative', Path(__file__).with_name('sprite.c'), DescriptorOracle(ROOT),
        {'negative': ('destination[7] = 0;', '= 0', '= 1'),
         'reversed': (stores, stores, 'destination[7] = 0; destination[6] = 0;')},
        emulated_entry=CANDIDATE, data_targets=DATA)
