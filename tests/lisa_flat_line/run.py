"""Differential contract for Lisa_DrawRasterFlatLine (0x51747, lisa3d.c)."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from integer_edges.run import linked_body
from lisa_line_common import CLIP_VA, FRAME_VA, LOOKUP_VA, ROWS_VA, WIDTH_VA, LineOracle
from port_harness_v2 import run_contract_v2
from table_init.contract import CANDIDATE

DATA = {
    '_g_lisaFlatLineClipWork': 0x4afdf0,
    '_g_lisaFlatLineColor': 0x4afe04,
    '_g_lisaFlatLineSteps': 0x4b3cde,
    '_g_lisaRasterCommandClip': CLIP_VA,
    '_g_lisaRasterCommandFrame': FRAME_VA,
    '_g_lisaRasterCommandLookup': LOOKUP_VA,
    '_g_lisaRasterizerWidth': WIDTH_VA,
    '_g_lisaRowOffsets': ROWS_VA,
}

if __name__ == '__main__':
    owner = 'decomp/src/lisa3d.c'
    manifest = sys.argv[sys.argv.index('--owner-manifest') + 1]
    oracle = LineOracle(
        ROOT, manifest,
        kind='flat', entry=0x451747, extent=2242,
        body_hash='5160e5a26e88da31cf6b1d7271d71dbc27efab46d68b01c2922d1c90f71df3e2',
        work_va=0x4afdf0, work_size=20,
        steps_va=0x4b3cde, steps_size=6,
        width_steps_va=0x4b3cd6,
        helper_names=('_Lisa_ClipRatio31', '_Lisa_MulHi32', '_Lisa_Sar8'),
        data_map=DATA,
    )
    run_contract_v2(
        'lisa-flat-line-v1', owner, owner, '_Lisa_DrawRasterFlatLine',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('err = 0x7fffu;', '0x7fffu', '0x0000u')},
        emulated_entry=CANDIDATE, targets=oracle.targets, data_targets=oracle.data_targets,
        check_linked_hook=linked_body,
    )
