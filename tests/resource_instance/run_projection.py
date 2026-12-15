"""Replay the vertex projector through its native per-instance caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from projection import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run

OWNER = 'decomp/src/graphics_resources.c'


if __name__ == '__main__':
    oracle = Oracle(ROOT)
    run('gfx-resource-projection-v1', OWNER, OWNER, '_Gfx_DrawResourceInstance',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('y *= scale_y;', 'scale_y', 'scale_x')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.data_targets,
        runtime=oracle.runtime)
