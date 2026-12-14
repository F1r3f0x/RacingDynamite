"""Replay Restore Settings through the production menu route and callback table."""

from pathlib import Path
import struct
import sys
from unittest.mock import patch

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CANDIDATE, DATA, TARGETS, RestoreOracle
from matching_core import Coff
import port_leaf_contract as leaf
from vendor_runtime import game_map

OWNER = 'decomp/src/menu.c'
ROUTE = '_Menu_TransitionPage'


def check_route(image, map_path, function, caller_obj, caller_symbol, symbol,
                targets, data_targets, runtime):
    pe = pefile.PE(str(image), fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    names = game_map(map_path.read_text())
    dispatch, caller, entry = [names[name]['address'] - base for name in (
        '_g_menuResourceCallbacks', caller_symbol, symbol)]
    body = leaf.bind_body(function, base + entry, {name: names[name]['address'] for name in targets},
                          {name: names[name]['address'] for name in data_targets})
    if body != pe.get_data(entry, len(body)) or pe.get_data(dispatch + 12, 4) != struct.pack('<I', base + entry):
        raise ValueError('Linked callback table does not contain the tested Restore Settings body')
    code, refs = Coff(caller_obj).function(caller_symbol)
    offset, = [offset for offset, name, kind in refs
               if name == '_g_menuPageRuntime' and kind == 6 and struct.unpack_from('<I', code, offset)[0] == 0x114]
    if pe.get_data(caller + offset, 4) != struct.pack('<I', names['_g_menuPageRuntime']['address'] + 0x114):
        raise ValueError('The linked menu route does not load the live callback table')
    return dict(leaf_rva=entry, caller_rva=caller, callback_load_rva=caller + offset, slot_rva=dispatch + 12)


if __name__ == '__main__':
    with patch.object(leaf, 'check_linked_call', check_route):
        leaf.run('menu-restore-settings-v1', OWNER, OWNER, ROUTE, Path(__file__).with_name('caller.c'),
                 RestoreOracle(ROOT), {'negative': ('control[1] = 1;', '= 1', '= 0')},
                 emulated_entry=CANDIDATE, targets=TARGETS, data_targets=DATA)
