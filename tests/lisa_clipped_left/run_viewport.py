"""Replay complete C clipped-left behavior and original game-parent pixels."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from viewport import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
import native_callers
if __name__=='__main__':
    oracle=Oracle(ROOT)
    run('lisa-clipped-left-viewport-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c','_Lisa_BuildClippedRasterLeftEdges',
        Path(__file__).with_name('caller.c'),oracle,{'negative':('edge->y0 = bound;', 'bound', '(bound + 256u)')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets,runtime=oracle.runtime)
