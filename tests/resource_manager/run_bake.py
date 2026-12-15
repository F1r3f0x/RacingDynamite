"""Replay lightmap baking through the native scene caller."""
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from bake import Oracle
from power import PowerEntry
import port_leaf_contract as leaf
from table_init.contract import CANDIDATE

OWNER = 'decomp/src/graphics_resources.c'


if __name__ == '__main__':
    oracle = Oracle(ROOT)
    power = PowerEntry(ROOT, oracle.image)
    verify_call = leaf.check_linked_call

    def verify_power_dispatch(image, map_path, body, owner, caller, callee, targets, data, runtime):
        result = verify_call(image, map_path, body, owner, caller, callee, targets, data, runtime)
        result['runtime_providers']['__CIpow'] = power.verify_linked(image, map_path)
        return result

    with patch.object(leaf, 'check_linked_call', verify_power_dispatch):
        leaf.run('gfx-resource-bake-v1', OWNER, OWNER, '_Gfx_DrawResourceScene',
                 Path(__file__).with_name('bake_caller.c'), oracle,
                 {'negative': ('uint32_t parameter[4], default_pixel = 45;', '45', '46')},
                 emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.data_targets,
                 runtime=oracle.runtime)
