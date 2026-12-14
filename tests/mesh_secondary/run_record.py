"""Check Gfx_SecondaryResourceOpNative through Gfx_TransformMeshSecondaryResources."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import RecordOracle, CANDIDATE


if __name__ == '__main__':
    oracle = RecordOracle(ROOT)
    run('secondary-record-v1', 'decomp/src/graphics_resources.c', 'decomp/src/graphics_resources.c',
        '_Gfx_TransformMeshSecondaryResources', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('return id;', 'id', '0')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
