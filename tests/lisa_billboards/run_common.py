"""Verify complete C billboard producers through the original scene dispatch."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle,SPECS
from lisa_billboards import native_calls,native_controls
from port_leaf_contract import run
from table_init.contract import CANDIDATE

def main(rva):
    oracle=Oracle(ROOT,rva);spec=SPECS[rva]
    mutations={'negative':('packet->x = x;','= x','= x + 256u')}
    if spec[2]==7:mutations['factor_spill']=('double factor, depth_coefficient;','double','volatile double')
    run('lisa-billboard-'+str(spec[2])+'-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c',
        '_Lisa_RenderVisibleSubmeshes',Path(__file__).with_name('caller.c'),oracle,mutations,
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets,runtime=oracle.runtime)
