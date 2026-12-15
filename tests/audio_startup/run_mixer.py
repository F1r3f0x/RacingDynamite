"""Replay the original mixer allocator and its audio lifecycle caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from mixer import CALLS, DATA, Oracle
from port_leaf_contract import run
from table_init.contract import CANDIDATE


if __name__ == '__main__':
    owner = 'decomp/src/audio.c'
    run('audio-init-mixer-v1', owner, owner, '_Audio_InitSoundSystem', Path(__file__).with_name('caller.c'),
        Oracle(ROOT), {'negative': ('*(int16_t *volatile *)&g_mixerRightBuffer = (int16_t *)(address + samples * 2u);',
                                    '2u', '4u')},
        emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA)
