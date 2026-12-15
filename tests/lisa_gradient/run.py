"""Replay complete C gradient behavior and all three native game callers."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
import native_callers
if __name__=='__main__':
    oracle=Oracle(ROOT)
    run('lisa-gradient-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c','_Lisa_DrawRasterTexturedTriangle',
        Path(__file__).with_name('caller.c'),oracle,
        {'negative':('g_lisaRasterUCorrections[1] = correction_value;','correction_value','(correction_value + 1u)')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets,runtime=oracle.runtime)
