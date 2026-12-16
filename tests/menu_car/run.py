"""Replay complete car-draw behavior and its native menu caller boundary."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle,CALLS
from table_init.contract import CANDIDATE
from font_scan.contract import locked_conversion
import native_controls,native_calls
from port_leaf_contract import run

o=Oracle(ROOT)
run('menu-car-draw-v1','decomp/src/menu.c','decomp/src/menu.c','_Menu_DrawPageFrame',
    Path(__file__).with_name('caller.c'),o,
    {'negative':('if (rotation >= 3600) descriptor->parameter_y = (int32_t)((uint32_t)rotation - 3600u);','3600u','3599u')},
    emulated_entry=CANDIDATE,targets=CALLS,data_targets=o.bindings,runtime=locked_conversion(ROOT,o.image))
