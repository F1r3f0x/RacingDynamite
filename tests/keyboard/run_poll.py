"""Compare Input_PollNative and verify the call from Input_TimerCallbackNative@20."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from keyboard import Keyboard, CANDIDATE, POLL
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Keyboard(ROOT, POLL)
    run('input-buffered-poll-v1', 'decomp/src/input.c', 'decomp/src/input.c',
        '_Input_TimerCallbackNative@20', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('Input_QueueCharacterNative(1, record->dwOfs & 0xffu);',
                      'record->dwOfs & 0xffu', 'key')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
