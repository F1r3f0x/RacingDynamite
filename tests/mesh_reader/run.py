"""Test the 3DS reader through the format dispatcher."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import MeshOracle, CANDIDATE


if __name__ == '__main__':
    oracle = MeshOracle(ROOT)
    run('mesh-reader-v1', 'decomp/src/graphics_mesh_reader.c', 'decomp/src/graphics_resources.c',
        '_Gfx_LoadMeshByFormat', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_gfxMeshReadCursor = input;', 'input', 'input + 6')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
