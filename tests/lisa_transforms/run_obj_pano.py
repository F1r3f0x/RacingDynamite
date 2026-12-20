"""Differential contract for Lisa_TransformObjectVerticesPanorama (0x4ae20)."""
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
    oracle = TransformOracle('_Lisa_TransformObjectVerticesPanorama', 0x44ae20, 'object')
    owner = 'decomp/src/lisa3d.c'
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-transform-obj-pano-v1', owner, owner, '_Lisa_TransformObjectVerticesPanorama',
            Path(__file__).with_name('caller_obj_pano.c'), oracle,
            {'negative': (
                '    return Lisa_TransformObjectVerticesCore(x, y, z, object, mesh, 1);',
                '1);',
                '0);',
            )},
            emulated_entry=CANDIDATE, data_targets=oracle.data,
            targets=oracle.calls, check_linked_hook=linked_body,
        )
