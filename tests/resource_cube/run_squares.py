"""Replay one resource color helper and the native cube builder."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CANDIDATE, INIT_DATA, InitOracle
from port_leaf_contract import run

OWNER = 'decomp/src/graphics_resources.c'
CALLER = '_Gfx_BuildResourceColorCube'
DRIVER = Path(__file__).with_name('caller.c')


if __name__ == '__main__':
    run('resource-squares-v1', OWNER, OWNER, CALLER, DRIVER, InitOracle(ROOT),
        {'negative': ('mirror[-i] = square;', '= square', '= 0'),
         'recomputed': ('mirror[-i] = square;', '= square', '= i * i')},
        emulated_entry=CANDIDATE, data_targets=INIT_DATA)
