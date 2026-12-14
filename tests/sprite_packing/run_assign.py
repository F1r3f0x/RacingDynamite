"""Replay Gfx_AssignSpritePackingStorage through Gfx_SpriteImageOpNative."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ASSIGN, CALLS, CANDIDATE, DATA, PackingOracle, TEMPLATE


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('sprite-assign-v1', owner, owner, '_Gfx_SpriteImageOpNative',
        Path(__file__).with_name('caller.c'), PackingOracle(ROOT, ASSIGN),
        {'negative': ('image->stride = 256;', '256', '255')},
        emulated_entry=CANDIDATE, targets=CALLS[ASSIGN],
        data_targets=dict(DATA, _g_spritePackingTemplate=TEMPLATE))
