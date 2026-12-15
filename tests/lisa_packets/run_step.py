"""Replay complete C packet behavior, native original rows and three game parents."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from step import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
import native_callers
if __name__=='__main__':
    oracle=Oracle(ROOT)
    run('lisa-packets-step-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c','_Lisa_BuildRasterPackets',
        Path(__file__).with_name('caller.c'),oracle,{'negative':('g_lisaRasterEdgeState.start_x = (start_component << 8) + product;', 'product', '(product + 65536u)')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets,runtime=oracle.runtime)
