"""Replay the RGB midpoint and native exact-shading caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))

from contract import Oracle
from port_leaf_contract import run


if __name__ == '__main__':
    mutations = {
        'negative': ('output[component] = (first_channel + second_channel) / 2;',
                     'first_channel + second_channel', 'first_channel + second_channel + 1'),
    }
    run('color-rgb-pair-v1', 'decomp/src/color.c', 'decomp/src/color.c', '_Color_BuildShadingTableExact',
        Path(__file__).with_name('shading.c'), Oracle(ROOT, interpolate=False), mutations)
