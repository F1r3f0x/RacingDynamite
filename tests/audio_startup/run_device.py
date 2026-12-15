"""Replay the original DirectSound initializer and its audio lifecycle caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from device import CALLS, DATA, Oracle
from port_leaf_contract import run
from table_init.contract import CANDIDATE


if __name__ == '__main__':
    owner = 'decomp/src/audio.c'
    run('audio-init-device-v1', owner, owner, '_Audio_InitSoundSystem', Path(__file__).with_name('caller.c'),
        Oracle(ROOT), {'negative': ('*(volatile int32_t *)&g_dsIsPlaying = 1;', '1', '0')},
        emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA)
