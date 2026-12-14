"""Exercise scene setup through the race resolution caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from scene import SceneOracle, CANDIDATE


if __name__ == '__main__':
    oracle = SceneOracle(ROOT)
    run('race-graphics-scene-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_ConfigureScreenResolution', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_menuRasterContext.right = (int32_t)((uint32_t)width - 1);',
                      'width - 1', 'width - 2')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings,
        runtime=oracle.runtime)
