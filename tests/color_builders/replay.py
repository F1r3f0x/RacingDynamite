"""Replay a Windows color routine through a compiled fixture caller."""
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import ColorOracle
import port_leaf_contract as leaf
from table_init.contract import CANDIDATE

OWNER = 'decomp/src/color.c'
FIXTURE = Path(__file__).with_name('caller.c')


def run(contract_id, function, caller, mutation):
    oracle = ColorOracle(ROOT, function)
    verify_call = leaf.check_linked_call

    def verify_fixture_call(image, map_path, body, _production_obj, caller_symbol,
                            callee_symbol, targets, data_targets, runtime):
        # This fixture is the only located direct caller of the routine.
        fixture_obj = (image.parent / 'driver.obj').read_bytes()
        return verify_call(image, map_path, body, fixture_obj, caller_symbol, callee_symbol,
                           targets, data_targets, runtime)

    with patch.object(leaf, 'check_linked_call', verify_fixture_call):
        leaf.run(contract_id, OWNER, OWNER, caller, FIXTURE, oracle, {'negative': mutation},
                 emulated_entry=CANDIDATE, targets=oracle.targets)
