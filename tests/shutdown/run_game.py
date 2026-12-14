"""Exercise final cleanup through the native game shutdown entry."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CleanupOracle, CANDIDATE


if __name__ == '__main__':
    oracle = CleanupOracle(ROOT)
    run('shutdown-game-v1', 'decomp/src/platform.c', 'decomp/src/platform.c',
        '_Game_ShutdownGame', Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('samples = 1;', '1', '2')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
