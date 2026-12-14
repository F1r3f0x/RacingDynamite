"""Exercise Audio_BuildSampleEnvelope through the real sample loading chain."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import SampleOracle, CANDIDATE


if __name__ == '__main__':
    oracle = SampleOracle(ROOT, envelope=True)
    run('audio-sample-envelope-v1', 'decomp/src/audio.c', 'decomp/src/audio.c',
        '_Audio_LoadRawSample', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('record->envelope_shift = 8 - shift;', '8', '7')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
