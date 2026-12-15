"""Replay sprite submit and the actual native game caller."""
from pathlib import Path
import sys
ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT/'tools'), str(ROOT/'tests')]
from submit import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
OWNER = 'decomp/src/renderer.c'
if __name__ == '__main__':
    oracle = Oracle(ROOT)
    run('sprite-submit-v1', OWNER, 'decomp/src/graphics_sprite.c', '_Gfx_DrawSpriteNative',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_spritePreparedStorage[2] = (word4 & 255u) << 8;', '(word4 & 255u) << 8', '(((word4 & 255u) << 8) ^ 1u)')}, emulated_entry=CANDIDATE,
        targets=oracle.targets, data_targets=oracle.data_targets,
        runtime=getattr(oracle, 'runtime', {}))
