"""Differential contract for Lisa_CullObjects (0x49470)."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unittest.mock import patch
from integer_edges.run import linked_body
from lisa_command_tables import bind_packet_loop
from lisa_cull_objects.oracle import CullObjectsOracle
import port_harness_v2 as harness
from table_init.contract import CANDIDATE
from vendor_runtime import rename_imports

if __name__ == '__main__':
    oracle = CullObjectsOracle()
    owner = 'decomp/src/lisa3d.c'
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-cull-objects-v1', owner, owner, '_Lisa_CullObjects',
            Path(__file__).with_name('caller.c'), oracle,
            {'negative': (
                '    cm[2] = sp_sy;',
                'cm[2] = sp_sy;',
                'cm[2] = (float)(cp * sy);',
            )},
            emulated_entry=CANDIDATE, data_targets=oracle.data,
            targets=oracle.calls, check_linked_hook=linked_body,
        )
