"""Differential contract for Lisa_DrawRasterLookupLine (0x4f1fb, lisa3d.c)."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from integer_edges.run import linked_body
from lisa_line_common import CLIP_VA, FRAME_VA, LOOKUP_VA, ROWS_VA, WIDTH_VA, LineOracle
from port_harness_v2 import run_contract_v2
from table_init.contract import CANDIDATE

DATA = {
    '_g_lisaLookupLineWork': 0x4abe94,
    '_g_lisaLookupLineSteps': 0x4afd88,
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
        kind='lookup', entry=0x44f1fb, extent=3357,
        body_hash='a48acdd578b75afeb5f6918217040e74ee0ec69b90a840cacbebe8455702561b',
        work_va=0x4abe94, work_size=28,
        steps_va=0x4afd88, steps_size=12,
        width_steps_va=0x4afd80,
        helper_names=('_Lisa_DrawAttributeLine', '_Lisa_ClipRatio31', '_Lisa_MulHi32', '_Lisa_Sar8'),
        data_map=DATA,
    )
    run_contract_v2(
        'lisa-lookup-line-v1', owner, owner, '_Lisa_DrawRasterLookupLine',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            'Lisa_DrawAttributeLine(\n        command->endpoints,\n        command->shade_start,\n        command->shade_end,\n        (uint32_t)(uintptr_t)command->lookup_base,\n        1,\n        &g_lisaLookupLineWork,\n        &g_lisaLookupLineSteps);',
            'command->shade_start,', 'command->shade_start + 0x100u,')},
        emulated_entry=CANDIDATE, targets={'_Lisa_DrawAttributeLine': oracle.targets['_Lisa_DrawAttributeLine']},
        data_targets={'_g_lisaLookupLineWork': 0x4abe94, '_g_lisaLookupLineSteps': 0x4afd88},
        check_linked_hook=linked_body,
    )
