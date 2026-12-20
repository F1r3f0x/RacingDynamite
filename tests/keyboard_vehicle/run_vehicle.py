"""Compare keyboard controls and check the linked race input dispatcher."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from controls import Vehicle, CANDIDATE
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Vehicle(ROOT)
    run('input-keyboard-vehicle-v1', 'decomp/src/input.c', 'decomp/src/input.c',
        '_Input_DispatchActiveControl', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('if (value < 2) KEYBOARD_WORD(racer, 0x27c) = (int32_t)((uint32_t)value + 1u);',
                      '< 2', '< 1')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings, runtime=oracle.runtime)
