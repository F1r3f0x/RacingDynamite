"""Exercise Audio_ClearMixerScratchBuffers through the native pool mixer."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, MixerOracle


if __name__ == '__main__':
    oracle = MixerOracle(ROOT, 'ClearMixerScratchBuffers')
    run('audio-mixer-clear-v1', 'decomp/src/audio.c', 'decomp/src/audio.c',
        '_Audio_MixPoolToOutput', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_mixerRightClearFlag = 1;', '1', '0')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings)
