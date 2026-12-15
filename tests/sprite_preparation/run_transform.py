"""Replay sprite transform and the actual native game caller."""
from pathlib import Path
import sys
ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT/'tools'), str(ROOT/'tests')]
from transform import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
OWNER = 'decomp/src/renderer.c'
if __name__ == '__main__':
    oracle = Oracle(ROOT)
    run('sprite-transform-v1', OWNER, 'decomp/src/renderer.c', '_Gfx_RasterizeSpritePacket',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_transformedSpriteScratch.param_v0 = prepared[5] - 16u;', '16u', '15u')}, emulated_entry=CANDIDATE,
        targets=oracle.targets, data_targets=oracle.data_targets,
        runtime=getattr(oracle, 'runtime', {}))
