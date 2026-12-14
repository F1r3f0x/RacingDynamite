"""Test the legacy mesh reader through the format dispatcher."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import BinaryOracle, CANDIDATE


if __name__ == '__main__':
    oracle = BinaryOracle(ROOT)
    run('binary-mesh-v1', 'decomp/src/graphics_resources.c', 'decomp/src/graphics_resources.c',
        '_Gfx_LoadMeshByFormat', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('face[4u * i] = 3;', '= 3', '= 2')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets, runtime=oracle.runtime)
