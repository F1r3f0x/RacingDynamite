"""Replay complete C clipped packets and native game/direct caller payloads."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from clamp import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
import native_callers
if __name__=='__main__':
    oracle=Oracle(ROOT)
    run('lisa-uv-clip-clamp-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c','_Lisa_BuildClippedRasterPackets',
        Path(__file__).with_name('caller.c'),oracle,{'negative':('edge->u1 = edge->u1 - component;', 'component', '(component + 1u)')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets,runtime=oracle.runtime)
