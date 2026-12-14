"""Exercise Audio_LoadSampleBank through the real sample loading chain."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import BankOracle, CANDIDATE


if __name__ == '__main__':
    oracle = BankOracle(ROOT)
    run('audio-directories-bank-v1', 'decomp/src/audio.c', 'decomp/src/menu.c',
        '_Menu_InitAudio', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('group = group * 10u', '10u', '11u')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
