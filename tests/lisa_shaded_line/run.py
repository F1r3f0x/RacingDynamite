"""Differential contract for Lisa_DrawRasterShadedLine (0x549a3, lisa3d.c)."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from integer_edges.run import linked_body
from lisa_line_common import CLIP_VA, FRAME_VA, LOOKUP_VA, ROWS_VA, WIDTH_VA, LineOracle
from port_harness_v2 import run_contract_v2
from table_init.contract import CANDIDATE

DATA = {
    '_g_lisaShadedLineWork': 0x4b6530,
    '_g_lisaShadedLineSteps': 0x4ba424,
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
        kind='shaded', entry=0x4549a3, extent=3235,
        body_hash='22070a7f3ce50dcfdee7b95f5e067313fb408057327b0b2d1bc1653dc75fe681',
        work_va=0x4b6530, work_size=28,
        steps_va=0x4ba424, steps_size=12,
        width_steps_va=0x4ba41c,
        helper_names=('_Lisa_DrawAttributeLine', '_Lisa_ClipRatio31', '_Lisa_MulHi32', '_Lisa_Sar8'),
        data_map=DATA,
    )
    run_contract_v2(
        'lisa-shaded-line-v1', owner, owner, '_Lisa_DrawRasterShadedLine',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            'Lisa_DrawAttributeLine(\n        command->endpoints,\n        command->shade_start,\n        command->shade_end,\n        command->color_index_word,\n        0,\n        &g_lisaShadedLineWork,\n        &g_lisaShadedLineSteps);',
            'command->shade_start,', 'command->shade_start + 0x100u,')},
        emulated_entry=CANDIDATE, targets={'_Lisa_DrawAttributeLine': oracle.targets['_Lisa_DrawAttributeLine']},
        data_targets={'_g_lisaShadedLineWork': 0x4b6530, '_g_lisaShadedLineSteps': 0x4ba424},
        check_linked_hook=linked_body,
    )
