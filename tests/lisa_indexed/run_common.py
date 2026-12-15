"""Check complete indexed triangle producers and their actual scene caller."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle,SPECS
from lisa_indexed import native_calls,native_controls
from port_leaf_contract import run
from table_init.contract import CANDIDATE

def main(rva):
    spec=SPECS[rva];oracle=Oracle(ROOT,rva)
    run(f'lisa-indexed-{spec[2]}-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c',
        '_Lisa_RenderVisibleSubmeshes',Path(__file__).with_name('caller.c'),oracle,
        {'negative':('packet->x0 = first_x;','first_x','first_x + 256u')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets)
