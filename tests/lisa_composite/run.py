"""Replay original/C span ordering and actual parent/direct native callers."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle
from original_vectors import verify
from lisa_gradient.original_pixels import verify as verify_pixels
from table_init.contract import CANDIDATE
from port_leaf_contract import run
from lisa_left_clamp import native_binding
if __name__=='__main__':
    verify(ROOT);verify_pixels(ROOT)
    oracle=Oracle(ROOT)
    run('lisa-composite-span-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c',
        '_Lisa_DrawRasterCompositedTriangle',Path(__file__).with_name('caller.c'),oracle,
        {'negative':('LISA_COMPOSITE_WRITE(frame_work + group_index * 4u + 4, pixel);','pixel','(pixel ^ 1u)')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets)
