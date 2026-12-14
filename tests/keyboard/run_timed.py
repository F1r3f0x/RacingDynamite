"""Compare Input_InitTimedNative and verify the call from Input_ReinitializeNative."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from device import Open, CANDIDATE, TIMED
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Open(ROOT, TIMED)
    run('input-keyboard-timed-v1', 'decomp/src/input.c', 'decomp/src/input.c',
        '_Input_ReinitializeNative', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_nativeRepeatEpoch = now;',
                      'now', '0')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
