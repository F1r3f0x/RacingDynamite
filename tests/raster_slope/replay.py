"""Check the two renderer slope entries through a native cdecl fixture."""
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from oracle import Oracle
import port_leaf_contract as leaf
from table_init.contract import CANDIDATE

OWNER = 'decomp/src/renderer.c'
FIXTURE = Path(__file__).with_name('caller.c')


def run(contract, function):
    oracle = Oracle(ROOT, function)
    verify_call = leaf.check_linked_call

    def verify_fixture_call(image, map_path, body, _owner, caller, callee, targets, data, runtime):
        return verify_call(image, map_path, body, (image.parent / 'driver.obj').read_bytes(),
                           caller, callee, targets, data, runtime)

    with patch.object(leaf, 'check_linked_call', verify_fixture_call):
        leaf.run(contract, OWNER, OWNER, '_main', FIXTURE, oracle,
                 {'negative': ('if (start_y == end_y) return x1 < x0 ? (int32_t)0x80010000u : 0x7fff0000;',
                               '0x7fff0000', '0x7ffe0000')}, emulated_entry=CANDIDATE)
