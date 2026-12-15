"""Verify the complete object-grid allocator and its native menu call boundary."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import GridOracle,CANDIDATE
from lisa_grid import native_calls,native_controls
from port_leaf_contract import run
oracle=GridOracle(ROOT)
run('lisa-object-grid-v1','decomp/src/lisa3d.c','decomp/src/menu.c',
    '_Menu_InitMenuData',Path(__file__).with_name('caller.c'),oracle,
    {'negative':('object_cursor += sizeof(LisaSpatialObject);','sizeof(LisaSpatialObject)','sizeof(LisaSpatialObject) - 1u')},
    emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.bindings)
