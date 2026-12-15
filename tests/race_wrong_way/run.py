"""Replay the complete wrong-way update and actual native dispatcher span."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle,CALLS,BINDINGS
from font_scan.contract import locked_conversion
from table_init.contract import CANDIDATE
import native_calls,native_controls
from port_leaf_contract import run
o=Oracle(ROOT)
run('race-wrong-way-v1','decomp/src/race.c','decomp/src/game_state.c',
    '_Game_StateDispatcher',Path(__file__).with_name('caller.c'),o,
    {'negative':('if (*timer > 120) *timer = 120;','*timer = 120','*timer = 119')},
    emulated_entry=CANDIDATE,targets=CALLS,data_targets=BINDINGS,runtime=locked_conversion(ROOT,o.image))
