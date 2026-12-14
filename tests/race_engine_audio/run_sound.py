"""Compare race sound setup and check the linked stage-two loader."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from engine import Sound, CANDIDATE
from port_leaf_contract import run


if __name__ == '__main__':
    oracle = Sound(ROOT)
    run('race-engine-sound-init-v1', 'decomp/src/race_sound_init.c', 'decomp/src/race.c',
        '_Race_LoadStage2', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_raceSoundInit5530D0.latency_ticks = 10;',
                      '10', '11')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings, runtime=oracle.runtime)
