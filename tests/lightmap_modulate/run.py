"""Exercise texture modulation from the production lightmap baker."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ModulationOracle, CANDIDATE


if __name__ == '__main__':
    oracle = ModulationOracle(ROOT)
    run('lightmap-modulate-v1', 'decomp/src/math3d.c', 'decomp/src/graphics_resources.c',
        '_Gfx_BakeResourceLightmaps', ROOT / 'tests/lightmap_rgb/caller.c', oracle,
        {'negative': ('red = (red * texel[0]) >> 7;', '>> 7', '>> 6')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings,
        runtime=oracle.runtime)
