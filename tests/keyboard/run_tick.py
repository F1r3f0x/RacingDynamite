"""Compare Input_DispatchActiveControl and verify the call from Game_StateDispatcher."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from keyboard import Keyboard, CANDIDATE, TICK
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Keyboard(ROOT, TICK)
    run('input-race-dispatch-v1', 'decomp/src/input.c', 'decomp/src/game_state.c',
        '_Game_StateDispatcher', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('Race_ApplyVehicleControlSink(0, 0, 0, 0);',
                      '(0, 0, 0, 0)', '(1, 0, 0, 0)')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
