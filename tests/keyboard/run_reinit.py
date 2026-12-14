"""Compare Input_ReinitializeNative and verify the call from Menu_ToggleScreenModeCallback."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from keyboard import Keyboard, CANDIDATE, REINIT
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Keyboard(ROOT, REINIT)
    run('input-reinitialize-v1', 'decomp/src/input.c', 'decomp/src/menu.c',
        '_Menu_ToggleScreenModeCallback', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('return 1;',
                      '1', '0')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
