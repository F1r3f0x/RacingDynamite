"""Replay Gfx_AddSpritePackingBucket through Gfx_AssignSpritePackingStorage."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import BUCKET, CALLS, CANDIDATE, DATA, PackingOracle, TEMPLATE


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('sprite-bucket-v1', owner, owner, '_Gfx_AssignSpritePackingStorage',
        Path(__file__).with_name('caller.c'), PackingOracle(ROOT, BUCKET),
        {'negative': ('node->range_end = (uint32_t)size;', '(uint32_t)size', '(uint32_t)size + 1u')},
        emulated_entry=CANDIDATE, targets=CALLS[BUCKET],
        data_targets=dict(DATA, _g_spritePackingTemplate=TEMPLATE))
