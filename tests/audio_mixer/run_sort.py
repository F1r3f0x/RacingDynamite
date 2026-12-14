"""Exercise Audio_SortVoicesByPriority through the native pool mixer."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, SortOracle


if __name__ == '__main__':
    oracle = SortOracle(ROOT)
    run('audio-mixer-sort-v1', 'decomp/src/audio.c', 'decomp/src/audio.c',
        '_Audio_MixPoolToOutput', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('score *= (uint32_t)voice->priority_bias + 128u;', '128u', '0u')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
