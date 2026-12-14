"""Exercise Audio_LoadRawSample through the real sample loading chain."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import SampleOracle, CANDIDATE


if __name__ == '__main__':
    oracle = SampleOracle(ROOT, envelope=False)
    run('audio-sample-raw-v1', 'decomp/src/audio.c', 'decomp/src/audio.c',
        '_Audio_LoadSampleGroup', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('sample->sample_rate = 22050;', '22050', '11025')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
