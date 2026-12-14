"""Check Gfx_LoadTgaImageResource through Gfx_MeshReadChunk."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ImageOracle, CANDIDATE


if __name__ == '__main__':
    oracle = ImageOracle(ROOT, 'tga')
    run('mesh-image-tga-v1', 'decomp/src/graphics_resources.c', 'decomp/src/graphics_mesh_reader.c',
        '_Gfx_MeshReadChunk', Path(__file__).with_name('tga.c'), oracle,
        {'negative': ('sprite->words[4] = (uint32_t)file + id_bytes + (uint32_t)((int32_t)product / 8) + 18u;', '18u', '19u')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
