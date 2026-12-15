"""Check complete C selection and the real submesh caller/batch protocol."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle
from original_controls import verify
from table_init.contract import CANDIDATE
from port_leaf_contract import run
from lisa_left_clamp import native_binding
if __name__=='__main__':
    verify(ROOT);oracle=Oracle(ROOT)
    run('lisa-handler-select-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c',
        '_Lisa_RenderVisibleSubmeshes',Path(__file__).with_name('caller.c'),oracle,
        {'negative':('quarter += 1u;','1u','2u')},emulated_entry=CANDIDATE,
        targets=oracle.targets,data_targets=oracle.data_targets)
