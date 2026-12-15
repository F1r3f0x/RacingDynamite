"""Replay complete C clipped-left behavior and original game-parent pixels."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from emitter import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
import native_callers
if __name__=='__main__':
    oracle=Oracle(ROOT)
    run('lisa-clipped-left-emitter-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c','_Lisa_BuildClippedRasterLeftEdges',
        Path(__file__).with_name('caller.c'),oracle,{'negative':('*(volatile uint32_t *)(uintptr_t)output_address = emitted;', 'emitted', '(emitted + 1u)')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets)
