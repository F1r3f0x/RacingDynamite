"""Replay a complete triangle parent and its production caller."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle
from table_init.contract import CANDIDATE
from port_leaf_contract import run
if __name__=='__main__':
    oracle=Oracle(ROOT,'Gfx_RasterizeWorkspaceAClippedTriangle')
    run('triangle-parent-workspace-clipped-v1','decomp/src/renderer.c','decomp/src/renderer.c','_Gfx_RasterizeWorkspaceATriangle',
        Path(__file__).with_name('caller.c'),oracle,{'negative':('bound = g_triangleViewportState.clip_top_fixed; comparison = g_triangleVertices.y2; if (comparison < bound)', '<', '>=')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets)
