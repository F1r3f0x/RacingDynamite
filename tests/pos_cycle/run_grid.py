"""Check SRF pointer relocation and real pool-backed loading."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from surface_grid import SurfaceGrid, CANDIDATE
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = SurfaceGrid(ROOT)
    run('race-surface-grid-v1', 'decomp/src/menu.c', 'decomp/src/race.c',
        '_Race_LoadStage3', Path(__file__).with_name('grid.c'), oracle,
        {'negative': ('node[5] += (uint32_t)base_offset;', '5', '4')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
