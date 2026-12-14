"""Replay the transparency table producer and the native race initializer."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))

from contract import Oracle
from port_leaf_contract import run


if __name__ == '__main__':
    mutations = {
        'negative': ('if (source != 0) *cell = (uint8_t)source;', '= (uint8_t)source', '= (uint8_t)destination'),
        'skip_intermediate': ('*cell = (uint8_t)destination;', '*cell', 'if (source == 0) *cell'),
    }
    run('color-transparency-v1', 'decomp/src/color.c', 'decomp/src/race.c', '_Race_InitTransparencyTable',
        Path(__file__).with_name('caller.c'), Oracle(ROOT), mutations)
