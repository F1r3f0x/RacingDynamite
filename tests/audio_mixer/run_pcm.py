"""Exercise Audio_ConvertScratchToOutput through the native pool mixer."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CANDIDATE, MixerOracle


if __name__ == '__main__':
    oracle = MixerOracle(ROOT, 'ConvertScratchToOutput')
    run('audio-mixer-pcm-v1', 'decomp/src/audio.c', 'decomp/src/audio.c',
        '_Audio_MixPoolToOutput', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('uint32_t bias = signed_pcm ? 0 : 0x8000u;', '0x8000u', '0x4000u')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings)
