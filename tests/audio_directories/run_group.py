"""Exercise Audio_LoadSampleGroup through the real sample loading chain."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import GroupOracle, CANDIDATE


if __name__ == '__main__':
    oracle = GroupOracle(ROOT)
    run('audio-directories-group-v1', 'decomp/src/audio.c', 'decomp/src/audio.c',
        '_Audio_LoadSampleBank', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('index = index * 10u', '10u', '11u')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
