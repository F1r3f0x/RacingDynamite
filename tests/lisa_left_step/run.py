"""Replay LISA left-step arithmetic, faults and real raster builder calls."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
from lisa_left_clamp import native_binding
if __name__=='__main__':
    oracle=Oracle(ROOT)
    run('lisa-left-step-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c',
        '_Lisa_BuildRasterLeftEdges',Path(__file__).with_name('caller.c'),oracle,
        {'negative':('g_lisaRasterEdgeState.start_x = (first_x << 8) + product;',
                     'product','(product + 65536u)')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets,runtime=oracle.runtime)
