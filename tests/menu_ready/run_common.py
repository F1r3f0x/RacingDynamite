"""Run one complete readiness function, with its own host-reply mutation."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import port_leaf_contract as leaf
from oracle import CALLS, CANDIDATE, LOAD, START, Oracle
from native import dispatcher_control


def execute(b):
    contract = f'menu-{b.name.lower()}-ready-v1'
    change = (f'g_menu{b.name}ReadyPacket[0] = {b.reply};', str(b.reply), str(b.request))
    # Generate the private reference beside the ordinary native control images.
    native = leaf.native
    try:
        leaf.native = dispatcher_control(b, native)
        leaf.run(contract, 'decomp/src/menu.c', 'decomp/src/game_state.c',
                 '_Game_StateDispatcher', Path(__file__).with_name('caller.c'),
                 Oracle(ROOT, b), {'negative': change}, emulated_entry=CANDIDATE,
                 targets=CALLS, data_targets=b.data)
    finally:
        leaf.native = native
