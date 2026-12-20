"""Differential contract for Lisa_TransformVertices (0x49e70)."""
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
    oracle = TransformOracle('_Lisa_TransformVertices', 0x449e70, 'scene')
    owner = 'decomp/src/lisa3d.c'
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-transform-verts-v1', owner, owner, '_Lisa_TransformVertices',
            Path(__file__).with_name('caller_verts.c'), oracle,
            {'negative': (
                '    g_lisaSceneOrientationMask = (*(double *)(cam + 0x30) <= 0.0) ? -1 : 0;',
                '-1 : 0;',
                '0 : -1;',
            )},
            emulated_entry=CANDIDATE, data_targets=oracle.data,
            targets=oracle.calls, check_linked_hook=linked_body,
        )
