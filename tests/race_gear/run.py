"""Replay automatic gear selection and its actual native keyboard CALL."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'tools'),str(ROOT/'tests')]
from oracle import Oracle,CALLS
from table_init.contract import CANDIDATE
import native_controls
from port_leaf_contract import run
o=Oracle(ROOT)
run('race-gear-v1','decomp/src/race.c','decomp/src/input.c','_Input_ApplyKeyboardVehicleControls',
 Path(__file__).with_name('caller.c'),o,
 {'negative':('*(volatile int32_t *)(player + counter_offset) = (int32_t)((uint32_t)counter + 1u);','1u','2u')},
 emulated_entry=CANDIDATE,targets=CALLS,data_targets=o.bindings,runtime=o.runtime)
