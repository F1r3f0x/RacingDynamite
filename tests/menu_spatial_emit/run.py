"""Check Menu_EmitSpatialTreeNodeTriangles through Menu_RegisterSpatialTreeNodes."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import EmitOracle, CANDIDATE


if __name__ == '__main__':
    oracle = EmitOracle(ROOT)
    run('menu-spatial-emit-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_RegisterSpatialTreeNodes', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('CURRENT_SPAN->triangle_word_offset = (uint16_t)((polygon - mesh_addr) >> 2);', '>> 2', '>> 1')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
