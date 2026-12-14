"""Check Gfx_TransformMeshSecondaryResources through Gfx_LoadMeshByFormat."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import TransformOracle, CANDIDATE


if __name__ == '__main__':
    oracle = TransformOracle(ROOT)
    run('secondary-transform-v1', 'decomp/src/graphics_resources.c', 'decomp/src/graphics_resources.c',
        '_Gfx_LoadMeshByFormat', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('descriptor.opaque24.words[2] = z;', '= z', '= y')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
