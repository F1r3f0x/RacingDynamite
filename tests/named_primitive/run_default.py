"""Replay Gfx_CopyNamedPrimitiveDefault through Gfx_CopyNamedPrimitiveDescriptor."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CALLS, CANDIDATE, DATA, DEFAULT, NamedOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('named-default-v1', owner, owner, '_Gfx_CopyNamedPrimitiveDescriptor',
        Path(__file__).with_name('caller.c'), NamedOracle(ROOT, DEFAULT),
        {'negative': ('view->owned_name = (void *)name;', '(void *)name', '0')},
        emulated_entry=CANDIDATE, targets=CALLS[DEFAULT], data_targets=DATA[DEFAULT])
