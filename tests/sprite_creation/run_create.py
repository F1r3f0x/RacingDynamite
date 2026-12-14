"""Run the native sprite creation wrapper and its descriptor constructor."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CALLS, CANDIDATE, DATA, CreateOracle


if __name__ == '__main__':
    run('sprite-create-v1', 'decomp/src/graphics_resources.c', 'decomp/src/graphics_dispatch.c',
        '_Gfx_SpriteCreateDescriptorNative', Path(__file__).with_name('caller.c'), CreateOracle(ROOT),
        {'negative': ('out[7] = out[4];', '= out[4]', '= 0')},
        emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA)
