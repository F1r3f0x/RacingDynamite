"""Replay color, allocation and scene behavior through native fixture callers."""
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from leaves import Oracle as LeafOracle
from scene import Oracle as SceneOracle
import port_leaf_contract as leaf
from table_init.contract import CANDIDATE

OWNER = 'decomp/src/graphics_resources.c'
FIXTURE = Path(__file__).with_name('caller.c')


def run(contract, function, caller, mutation):
    oracle = SceneOracle(ROOT) if function == 'Gfx_DrawResourceScene' else LeafOracle(ROOT, function)
    verify_call = leaf.check_linked_call

    def verify_fixture_call(image, map_path, body, _owner, caller_symbol, callee, targets, data, runtime):
        return verify_call(image, map_path, body, (image.parent / 'driver.obj').read_bytes(),
                           caller_symbol, callee, targets, data, runtime)

    with patch.object(leaf, 'check_linked_call', verify_fixture_call):
        leaf.run(contract, OWNER, OWNER, caller, FIXTURE, oracle, {'negative': mutation},
                 emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.data_targets)
