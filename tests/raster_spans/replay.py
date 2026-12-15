"""Replay the texture-span implementations and their public cdecl callers."""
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


def run(contract, function, caller, statement, old, new):
    oracle = Oracle(ROOT, function)
    verify_call = leaf.check_linked_call

    def verify_fixture_call(image, map_path, body, _owner, caller_symbol, callee, targets, data, runtime):
        return verify_call(image, map_path, body, (image.parent / 'driver.obj').read_bytes(),
                           caller_symbol, callee, targets, data, runtime)

    args = (contract, OWNER, OWNER, caller, FIXTURE, oracle, {'negative': (statement, old, new)})
    kwargs = dict(emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.data_targets)
    if caller.startswith('_Probe'):
        with patch.object(leaf, 'check_linked_call', verify_fixture_call):
            leaf.run(*args, **kwargs)
    else:
        leaf.run(*args, **kwargs)
