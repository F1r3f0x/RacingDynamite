"""Exercise Race_RestorePalette through resolution changes."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, RestoreOracle


if __name__ == '__main__':
    oracle = RestoreOracle(ROOT)
    run('race-palette-restore-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_ConfigureScreenResolution', ROOT / 'tests/race_palette/caller.c', oracle,
        {'negative': ('g_menuRasterContext.command_list = (int32_t)(uintptr_t)commands;',
                      '(int32_t)(uintptr_t)commands', '(int32_t)(uintptr_t)commands ^ 1')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings,
        runtime=oracle.runtime)
