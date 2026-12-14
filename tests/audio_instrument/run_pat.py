"""Exercise Audio_LoadPatSample through the real sample loading chain."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import InstrumentOracle, CANDIDATE


if __name__ == '__main__':
    oracle = InstrumentOracle(ROOT, pat=True)
    run('audio-instrument-pat-v1', 'decomp/src/audio.c', 'decomp/src/audio.c',
        '_Audio_LoadSampleGroup', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('if (header.mode & 2)', '& 2', '& 4')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
