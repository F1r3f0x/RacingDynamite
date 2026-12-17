"""Replay the grid builder and exercise it with the real registration and cell routines."""
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import BuildOracle, CANDIDATE
import port_leaf_contract as leaf

OWNER = 'decomp/src/menu.c'


if __name__ == '__main__':
    oracle = BuildOracle(ROOT)
    verify_call = leaf.check_linked_call

    def verify_fixture_call(image, map_path, body, _owner, caller, callee, targets, data, runtime):
        return verify_call(image, map_path, body, (image.parent / 'driver.obj').read_bytes(),
                           caller, callee, targets, data, runtime)

    with patch.object(leaf, 'check_linked_call', verify_fixture_call):
        leaf.run('menu-spatial-build-v1', OWNER, OWNER, '_main',
                 ROOT / 'tests/menu_spatial_cell/caller.c', oracle,
                 {'negative': ('while (roots_left > 0)', '> 0', '> 1')},
                 emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.bindings)
