"""Replay the chain copier with its kind-3 caller and two failing controls."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import ALLOC, CANDIDATE, ChainOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('parameter-chain-v1', owner, owner, '_Gfx_CopyPrimitiveKind3Parameters',
        Path(__file__).with_name('caller.c'), ChainOracle(ROOT),
        {'negative': ('*slot = 0;', '= 0', '= (void *)1'),
         'packed': ('slot += 2;', '2', '1')},
        emulated_entry=CANDIDATE, targets={'_Gfx_AllocBytes': ALLOC})
