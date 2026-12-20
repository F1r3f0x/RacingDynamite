"""Replay complete menu spline helpers and their actual game callers."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle
from table_init.contract import CANDIDATE
import native_calls,native_controls
from port_leaf_contract import run

def execute(rva):
    o=Oracle(ROOT,rva)
    if rva==0x15ee0:
        contract,caller_owner,caller_symbol='menu-track-centroid-v1','decomp/src/track_spline_load.c','_Race_LoadTrackSplines'
        mutation=('if (hits == 1u || hits == 2u)','hits == 1u || hits == 2u','hits == 1u')
    else:
        contract,caller_owner,caller_symbol='menu-spline-lookup-v1','decomp/src/race_ai_control.c','_Race_UpdateAiController'
        mutation=('if (*(volatile int32_t *)&g_CurrentTrackIndex == 0 && (int16_t)section >= 0xAB && (int16_t)section <= 0xAD)','0xAD','0xAC')
    run(contract,'decomp/src/menu.c',caller_owner,caller_symbol,Path(__file__).with_name('caller.c'),o,{'negative':mutation},emulated_entry=CANDIDATE,data_targets=o.bindings)
