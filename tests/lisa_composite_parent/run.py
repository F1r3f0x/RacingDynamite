"""Review the complete C parent through production children and native dispatcher."""
from pathlib import Path
import argparse,sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle
from lisa_gradient.original_pixels import verify
from port_behavior import build_contract_owner
from table_init.contract import CANDIDATE
from port_leaf_contract import run
from lisa_left_clamp import native_binding
if __name__=='__main__':
    parser=argparse.ArgumentParser(add_help=False);parser.add_argument('--owner-manifest',type=Path)
    args,_=parser.parse_known_args()
    manifest=args.owner_manifest or build_contract_owner(ROOT,'decomp/src/lisa3d.c')
    if args.owner_manifest is None:sys.argv.extend(['--owner-manifest',str(manifest)])
    verify(ROOT);oracle=Oracle(ROOT,manifest)
    run('lisa-composite-parent-v1','decomp/src/lisa3d.c','decomp/src/lisa3d.c',
        '_Lisa_ExecuteRasterCommands',Path(__file__).with_name('caller.c'),oracle,
        {'negative':('g_lisaRasterTriangle.x0 = value;','value','(value + 256u)')},
        emulated_entry=CANDIDATE,targets=oracle.targets,data_targets=oracle.data_targets)
