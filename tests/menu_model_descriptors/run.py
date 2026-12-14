"""Test the model descriptor pass through the scene loader."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import DescriptorOracle, CANDIDATE


if __name__ == '__main__':
    oracle = DescriptorOracle(ROOT)
    run('menu-model-descriptors-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_LoadModelChunks', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('length = (uint32_t)((int32_t)header[1] / 4);', '/ 4', '/ 2')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings)
