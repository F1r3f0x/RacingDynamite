"""Replay HUD selection through Race_InitHudAssets."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import LayoutOracle, CANDIDATE


if __name__ == '__main__':
    oracle = LayoutOracle(ROOT)
    run('hud-layout-v1', 'decomp/src/race.c', 'decomp/src/race.c',
        '_Race_InitHudAssets', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('if (layout == 2)', '2', '1')},
        emulated_entry=CANDIDATE, data_targets=oracle.bindings)
