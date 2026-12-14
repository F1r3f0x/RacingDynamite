"""Replay Gfx_RemoveNamePair through Gfx_NamedPrimitiveOpNative."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CALLS, CANDIDATE, REMOVE, NamedOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('name-pair-remove-v1', owner, owner, '_Gfx_NamedPrimitiveOpNative',
        Path(__file__).with_name('caller.c'), NamedOracle(ROOT, REMOVE),
        {'negative': ('if (home < (int32_t)gap &&', 'home <', 'home <=')},
        emulated_entry=CANDIDATE, targets=CALLS[REMOVE])
