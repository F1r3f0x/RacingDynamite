"""Replay RGB interpolation and the native palette blend caller."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))

from contract import Oracle
from port_leaf_contract import run


if __name__ == '__main__':
    mutations = {
        'negative': ('output[component] = (int32_t)sum / 256;', '256', '512'),
        'cached_alpha': ('uint32_t sum = second_channel * (uint32_t)alpha + first_channel * inverse;',
                         '(uint32_t)alpha', '(256u - inverse)'),
    }
    run('color-rgb-interpolate-v1', 'decomp/src/color.c', 'decomp/src/color.c', '_Color_BuildBlendTable',
        Path(__file__).with_name('blend.c'), Oracle(ROOT, interpolate=True), mutations)
