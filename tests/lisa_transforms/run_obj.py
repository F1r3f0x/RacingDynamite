"""Differential contract for Lisa_TransformObjectVertices (0x4a900)."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unittest.mock import patch
from integer_edges.run import linked_body
from lisa_command_tables import bind_packet_loop
from lisa_transforms.oracle import TransformOracle
import port_harness_v2 as harness
from table_init.contract import CANDIDATE
from vendor_runtime import rename_imports

if __name__ == '__main__':
    oracle = TransformOracle('_Lisa_TransformObjectVertices', 0x44a900, 'object')
    owner = 'decomp/src/lisa3d.c'
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-transform-obj-v1', owner, owner, '_Lisa_TransformObjectVertices',
            Path(__file__).with_name('caller_obj.c'), oracle,
            {'negative': (
                '    return Lisa_TransformObjectVerticesCore(x, y, z, object, mesh, 0);',
                '0);',
                '1);',
            )},
            emulated_entry=CANDIDATE, data_targets=oracle.data,
            targets=oracle.calls, check_linked_hook=linked_body,
        )
