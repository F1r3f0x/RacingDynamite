"""Check Gfx_LoadLegacyImageResource through Gfx_LoadLegacyBinaryMesh."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ImageOracle, CANDIDATE


if __name__ == '__main__':
    oracle = ImageOracle(ROOT, 'legacy')
    run('mesh-image-legacy-v1', 'decomp/src/graphics_resources.c', 'decomp/src/graphics_resources.c',
        '_Gfx_LoadLegacyBinaryMesh', Path(__file__).with_name('legacy.c'), oracle,
        {'negative': ('sprite->words[4] = (uint32_t)file + 0x34eu;', '0x34eu', '0x34fu')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
