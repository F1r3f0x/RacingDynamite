"""Replay complete script-frame behavior through the actual menu frame CALL."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle,CALLS
from table_init.contract import CANDIDATE
import native_controls,native_calls
from port_leaf_contract import run

o=Oracle(ROOT)
run('menu-script-frame-v1','decomp/src/menu.c','decomp/src/menu.c','_Menu_DrawPageFrame',
 Path(__file__).with_name('caller.c'),o,{'negative':('next_offset += 1u;','1u','2u')},
 emulated_entry=CANDIDATE,targets=CALLS,data_targets=o.bindings)
