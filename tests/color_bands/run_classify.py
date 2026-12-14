"""Check Color_ClassifyPaletteBands through Color_BuildShadingTableBanded."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ClassifyOracle, CANDIDATE


if __name__ == '__main__':
    oracle = ClassifyOracle(ROOT)
    run('band-classify-v1', 'decomp/src/color.c', 'decomp/src/color.c',
        '_Color_BuildShadingTableBanded', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('if ((band == 0 && brightness < 96) ||', '< 96', '<= 96')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings, targets=oracle.targets)
