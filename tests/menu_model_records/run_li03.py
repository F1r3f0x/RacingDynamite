"""Check Menu_ParseModelChunkDualTable through Menu_LoadModelChunks."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ModelOracle, CANDIDATE


if __name__ == '__main__':
    oracle = ModelOracle(ROOT, 'li03')
    run('menu-model-li03-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_LoadModelChunks', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('dest[offset + field] = (uint32_t)(int16_t)src[field] << 8;', '(int16_t)', '(uint16_t)')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
