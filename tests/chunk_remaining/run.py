"""Replay the chunk-tail predicate and its native resource parser caller."""

from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CANDIDATE, DATA, ChunkOracle
from port_leaf_contract import run


if __name__ == '__main__':
    comparison = 'return end > g_chunkInputCursor;'
    run('chunk-remaining-v1', 'decomp/src/chunk_input.c', 'decomp/src/chunk_input.c',
        '_ChunkInput_ParseResourceEntries', Path(__file__).with_name('caller.c'), ChunkOracle(ROOT),
        {'negative': (comparison, '>', '<'), 'inclusive': (comparison, '>', '>=')},
        emulated_entry=CANDIDATE, data_targets=DATA)
