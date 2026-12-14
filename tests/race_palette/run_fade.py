"""Exercise Race_FadePalette through resolution changes."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, FadeOracle


if __name__ == '__main__':
    oracle = FadeOracle(ROOT)
    run('race-palette-fade-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_ConfigureScreenResolution', ROOT / 'tests/race_palette/caller.c', oracle,
        {'negative': ('output[index] = (uint8_t)(old + step);',
                      'old + step', 'old - step')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings,
        runtime=oracle.runtime)
