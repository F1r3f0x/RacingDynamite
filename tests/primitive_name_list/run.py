"""Replay primitive name list creation and removal."""
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from oracle import Oracle
import port_leaf_contract as leaf
from table_init.contract import CANDIDATE

OWNER = 'decomp/src/graphics_resources.c'


if __name__ == '__main__':
    oracle = Oracle(ROOT)
    verify_call = leaf.check_linked_call

    def verify_fixture_call(image, map_path, body, _owner, caller, callee, targets, data, runtime):
        return verify_call(image, map_path, body, (image.parent / 'driver.obj').read_bytes(),
                           caller, callee, targets, data, runtime)

    with patch.object(leaf, 'check_linked_call', verify_fixture_call):
        leaf.run('gfx-resource-primitive-list-v1', OWNER, OWNER, '_main', Path(__file__).with_name('caller.c'),
                 oracle, {'negative': ('if (name[matching] == 0)', 'name[matching] == 0',
                                       'name[matching] == 0 && matching == length')},
                 emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.data_targets)
