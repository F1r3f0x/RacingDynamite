"""Exercise Font_Parse through the Windows file loader."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ParseOracle, CANDIDATE


if __name__ == '__main__':
    oracle = ParseOracle(ROOT)
    run('font-parse-v1', 'decomp/src/font.c', 'decomp/src/font.c',
        '_Font_Load', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('descriptor.words[2] = (int16_t)header->spacing;', 'spacing', 'height')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
