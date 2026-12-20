"""Verify the complete C helper through its real wrappers and scene caller."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle
from lisa_depth_blend import native_calls,native_controls
from port_leaf_contract import run
from table_init.contract import CANDIDATE
oracle=Oracle(ROOT)
run('lisa-depth-blend-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c',
    '_Lisa_EmitTransparentDepthBlendTriangle',Path(__file__).with_name('caller.c'),oracle,
    {'negative':('expanded_packet->x0 = first_x;','first_x','first_x + 256u'),
     'rounded_factor':('double factor;','double','volatile float')},
    emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets,runtime=oracle.runtime)
