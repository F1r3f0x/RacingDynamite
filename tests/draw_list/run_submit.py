"""Check Gfx_SubmitDrawListTriangleRequest through Gfx_SpriteDrawListNative."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import SubmitOracle, CANDIDATE


if __name__ == '__main__':
    oracle = SubmitOracle(ROOT)
    run('draw-list-submit-v1', 'decomp/src/renderer.c', 'decomp/src/renderer.c',
        '_Gfx_SpriteDrawListNative', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('packet[13] = request[3][0];', '[0]', '[1]')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
