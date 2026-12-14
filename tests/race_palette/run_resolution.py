"""Exercise Race_ConfigureScreenResolution through resolution changes."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, ResolutionOracle


if __name__ == '__main__':
    oracle = ResolutionOracle(ROOT)
    run('race-palette-resolution-v1', 'decomp/src/race.c', 'decomp/src/input.c',
        '_Input_ProcessRaceHotkeys', ROOT / 'tests/race_palette/caller.c', oracle,
        {'negative': ('g_nativeSurfaceBitDepth = 8;',
                      '8', '16')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings,
        runtime=oracle.runtime)
