"""Differential contract for Lisa_DrawRasterWrappedUvTriangle (0x52050)."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unittest.mock import patch
from lisa_opaque_spans.triangle_oracle import TexturedTriangleOracle
from integer_edges.run import linked_body
from lisa_command_tables import bind_packet_loop
import port_harness_v2 as harness
from table_init.contract import CANDIDATE
from vendor_runtime import rename_imports

if __name__ == '__main__':
    oracle = TexturedTriangleOracle('_Lisa_DrawRasterWrappedUvTriangle', 0x452050, 1815, 22)
    owner = 'decomp/src/lisa3d.c'
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2(
            'lisa-wrapped-uv-triangle-v1', owner, owner, '_Lisa_DrawRasterWrappedUvTriangle',
            Path(__file__).with_name('caller.c'), oracle,
            {'negative': (
                '    g_lisaRasterTriangle.x0 = value;',
                'value;',
                '(value + 256u);',
            )},
            emulated_entry=CANDIDATE, data_targets=oracle.data,
            targets=oracle.calls, check_linked_hook=linked_body,
        )
