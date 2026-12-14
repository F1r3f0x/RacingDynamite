"""Replay Gfx_CopyNamedPrimitiveDescriptor through Gfx_CopyNamedPrimitiveByStem."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from port_leaf_contract import run
from contract import CALLS, CANDIDATE, DATA, DESCRIPTOR, NamedOracle


if __name__ == '__main__':
    owner = 'decomp/src/graphics_resources.c'
    run('named-descriptor-v1', owner, owner, '_Gfx_CopyNamedPrimitiveByStem',
        Path(__file__).with_name('caller.c'), NamedOracle(ROOT, DESCRIPTOR),
        {'negative': ('view->owned_parameters = parameters;', 'parameters', '0')},
        emulated_entry=CANDIDATE, targets=CALLS[DESCRIPTOR], data_targets=DATA[DESCRIPTOR])
