"""Replay gradient arithmetic and a native triangle rasterizer caller."""
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]

from oracle import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run

OWNER='decomp/src/renderer.c'

if __name__=='__main__':
    oracle=Oracle(ROOT)
    run('raster-texture-gradients-v1',OWNER,OWNER,'_Gfx_RasterizeTexturedTriangle',
        Path(__file__).with_name('caller.c'),oracle,
        {'negative':('g_triangleTextureGradients.texture_u = quotient;','quotient','(quotient ^ 1u)')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets)
