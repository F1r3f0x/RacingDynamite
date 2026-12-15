"""Replay the instance draw entry through its native resource scene caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from instance import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run

OWNER = 'decomp/src/graphics_resources.c'


if __name__ == '__main__':
    oracle = Oracle(ROOT)
    run('gfx-resource-instance-v1', OWNER, OWNER, '_Gfx_DrawResourceScene',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('Gfx_ProjectResourceVertices(surface.parameters, projection.parameters, '
                      '&rotation, points, tx, ty, tz);', 'ty', 'tx')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.data_targets)
