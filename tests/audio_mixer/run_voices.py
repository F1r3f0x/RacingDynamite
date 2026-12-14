"""Exercise Audio_ProcessVoiceList through the native pool mixer."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, VoiceOracle


if __name__ == '__main__':
    oracle = VoiceOracle(ROOT)
    run('audio-mixer-voices-v1', 'decomp/src/audio.c', 'decomp/src/audio.c',
        '_Audio_MixPoolToOutput', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_mixerLeftClearFlag = 0;', '0', '1')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
