"""Replay the emitter-corrected boundary and its native caller."""
from pathlib import Path
import sys
ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT/'tools'), str(ROOT/'tests')]
from emitter import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
OWNER = 'decomp/src/renderer.c'
if __name__ == '__main__':
    oracle = Oracle(ROOT, 'corrected')
    run('raster-emitter-corrected-v1', OWNER, OWNER, '_Gfx_BuildCorrectedTriangleEdge',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('output->texture_u = GFX_EDGE_SAR(value, 8);', 'GFX_EDGE_SAR(value, 8)', '(GFX_EDGE_SAR(value, 8) ^ 1u)')}, emulated_entry=CANDIDATE,
        targets=oracle.targets, data_targets=oracle.data_targets)
