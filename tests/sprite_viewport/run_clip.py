"""Check Gfx_SpriteSetClipNative through Gfx_SpriteSetStateNative."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ViewportOracle, CANDIDATE


if __name__ == '__main__':
    oracle = ViewportOracle(ROOT, 'clip')
    run('viewport-clip-v1', 'decomp/src/renderer.c', 'decomp/src/renderer.c',
        '_Gfx_SpriteSetStateNative', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('g_triangleViewportState.clip_bottom_integer = viewport_bottom;', 'viewport_bottom', 'viewport_right')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings)
