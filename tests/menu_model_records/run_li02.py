"""Check Menu_ParseModelChunkSingleTable through Menu_LoadModelChunks."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ModelOracle, CANDIDATE


if __name__ == '__main__':
    oracle = ModelOracle(ROOT, 'li02')
    run('menu-model-li02-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_LoadModelChunks', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('if (index > 30u)', '30u', '29u')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
