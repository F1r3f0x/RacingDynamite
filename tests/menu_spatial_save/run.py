"""Replay the serializer and check a file produced from a native grid."""
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import SaveOracle
from table_init.contract import CANDIDATE
import port_leaf_contract as leaf

OWNER = 'decomp/src/menu.c'


if __name__ == '__main__':
    oracle = SaveOracle(ROOT)
    verify_call = leaf.check_linked_call

    def verify_fixture_call(image, map_path, body, _owner, caller, callee, targets, data, runtime):
        return verify_call(image, map_path, body, (image.parent / 'driver.obj').read_bytes(),
                           caller, callee, targets, data, runtime)

    with patch.object(leaf, 'check_linked_call', verify_fixture_call):
        leaf.run('menu-spatial-save-v1', OWNER, OWNER, '_main', ROOT / 'tests/menu_spatial_save/caller.c',
                 oracle, {'negative': ('out[5] -= (uint32_t)base_offset;', '-=', '+=')},
                 emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
