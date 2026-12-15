"""Check one complete producer and its authentic native indirect caller."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle,SPECS
from original_controls import verify
from lisa_primitives import native_calls
from port_leaf_contract import run
from table_init.contract import CANDIDATE

def main(rva):
    spec=SPECS[rva]
    verify(ROOT,rva,Path(__file__).parent)
    oracle=Oracle(ROOT,rva)
    run(f'lisa-primitive-{spec[2]}-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c',
        '_Lisa_RenderVisibleSubmeshes',Path(__file__).with_name(f'caller_{spec[2]}.c'),oracle,
        {'negative':('packet[1] = first_x;','first_x','first_x + 256u')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets)
