"""Replay viewport and menu presentation effects in the measured C owners."""
from contextlib import nullcontext
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import ViewportOracle
import port_leaf_contract as leaf
from table_init.contract import CANDIDATE


def run(contract_id, symbol, filename, owner, caller_owner, caller, negative):
    oracle = ViewportOracle(ROOT, symbol)
    verify_call = leaf.check_linked_call

    def verify_fixture_call(image, map_path, body, _obj, caller_symbol, callee_symbol, targets, data, runtime):
        # These two fixtures call the production leaf explicitly and validate the linked edge.
        return verify_call(image, map_path, body, (image.parent / 'driver.obj').read_bytes(),
                           caller_symbol, callee_symbol, targets, data, runtime)

    context = (patch.object(leaf, 'check_linked_call', verify_fixture_call)
               if caller_owner is None else nullcontext())
    with context:
        leaf.run(contract_id, owner, caller_owner or owner, caller, Path(__file__).with_name(filename),
                 oracle, {'negative': negative}, emulated_entry=CANDIDATE,
                 targets=oracle.targets, data_targets=oracle.data_targets)
