"""Check Menu_DrawGlyph through Menu_DrawBackgroundNode."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import GlyphOracle, CANDIDATE


if __name__ == '__main__':
    oracle = GlyphOracle(ROOT)
    run('menu-glyph-v1', 'decomp/src/menu.c', 'decomp/src/menu.c',
        '_Menu_DrawBackgroundNode', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('for (y = 0; y < 19; ++y)', '19', '18')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings)
