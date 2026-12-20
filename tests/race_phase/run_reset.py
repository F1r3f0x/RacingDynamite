"""Compare Race_ResetState and check the linked call from Race_LoadStage3."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from reset_cases import Reset, CANDIDATE
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Reset(ROOT)
    run('race-state-reset-v1', 'decomp/src/race_state_reset.c', 'decomp/src/race.c',
        '_Race_LoadStage3', Path(__file__).with_name('reset.c'), oracle,
        {'negative': ('g_joystickDevices[1].enabled = second_enabled;',
                      'second_enabled', '0')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
