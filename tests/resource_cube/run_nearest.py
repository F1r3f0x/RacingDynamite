"""Replay one resource color helper and the native cube builder."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CANDIDATE, DATA, SearchOracle
from port_leaf_contract import run

OWNER = 'decomp/src/graphics_resources.c'
CALLER = '_Gfx_BuildResourceColorCube'
DRIVER = Path(__file__).with_name('caller.c')


if __name__ == '__main__':
    run('resource-nearest-v1', OWNER, OWNER, CALLER, DRIVER, SearchOracle(ROOT),
        {'negative': ('if ((int32_t)distance < best_distance)', '<', '<='),
         'zeroed': ('int32_t best_index = *fallback;', '*fallback', '0')},
        emulated_entry=CANDIDATE, data_targets=DATA)
