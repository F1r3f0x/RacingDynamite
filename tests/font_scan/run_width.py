"""Check Font_GetTextWidth through Race_DrawLoadingProgress."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import FontOracle, CANDIDATE


if __name__ == '__main__':
    oracle = FontOracle(ROOT)
    run('font-width-v1', 'decomp/src/font.c', 'decomp/src/race.c',
        '_Race_DrawLoadingProgress', Path(__file__).with_name('width.c'), oracle,
        {'negative': ('if (present == 1)', '1', '2')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings,
        targets=oracle.targets, runtime=oracle.runtime)
