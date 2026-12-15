"""Replay a platform CD operation and its function-scoped mutation."""
from contextlib import nullcontext
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CdOracle
import port_leaf_contract as leaf
from table_init.contract import CANDIDATE

OWNER = 'decomp/src/audio.c'
FIXTURE = Path(__file__).with_name('caller.c')


def run(contract_id, name, control):
    oracle = CdOracle(ROOT, name)
    direct_fixture = name == 'Audio_SeekCDTrack'
    verify_call = leaf.check_linked_call

    def verify_fixture_call(image, map_path, body, _owner, caller, callee, targets, data, runtime):
        return verify_call(image, map_path, body, (image.parent / 'driver.obj').read_bytes(),
                           caller, callee, targets, data, runtime)

    caller_owner = OWNER if direct_fixture else 'decomp/src/platform.c'
    caller = '_CdSeekFixture' if direct_fixture else '_Game_InitState'
    context = patch.object(leaf, 'check_linked_call', verify_fixture_call) if direct_fixture else nullcontext()
    with context:
        leaf.run(contract_id, OWNER, caller_owner, caller, FIXTURE, oracle,
                 {'negative': control}, emulated_entry=CANDIDATE,
                 targets=oracle.targets, data_targets=oracle.data_targets)
