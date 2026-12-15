"""Replay complete C clipped packets and native game/direct caller payloads."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from builder import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
import native_callers
if __name__=='__main__':
    oracle=Oracle(ROOT)
    run('lisa-uv-clip-builder-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c','_Lisa_DrawRasterTexturedTriangle',
        Path(__file__).with_name('caller.c'),oracle,{'negative':('cursor.x16_16 = start_x;\n        cursor.u = start_u;\n        cursor.output = (uint32_t *)(uintptr_t)((uint32_t)(uintptr_t)workspace + 8u);', 'start_x', '(start_x + 65536u)')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets)
