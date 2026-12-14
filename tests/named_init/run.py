"""Exercise the primitive initializer's terminal transfer into the named defaults."""
from pathlib import Path
import struct
import sys
from unittest.mock import patch

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from contract import CALLS, CANDIDATE, DATA, NamedInitOracle
from matching_core import Coff
import port_leaf_contract as leaf
from vendor_runtime import game_map

OWNER = 'decomp/src/graphics_resources.c'


def check_tail(image, map_path, function, caller_obj, caller_symbol, symbol,
               targets, data_targets, runtime):
    pe = pefile.PE(str(image), fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    names = game_map(map_path.read_text())
    entry = names[symbol]['address']
    caller = names[caller_symbol]['address']
    calls = {name: names[name]['address'] for name in targets}
    data = {name: names[name]['address'] for name in data_targets}
    body = leaf.bind_body(function, entry, calls, data)
    if runtime or pe.get_data(entry - base, len(body)) != body:
        raise ValueError('Linked initializer differs from tested body or bindings')
    code, refs = Coff(caller_obj).function(caller_symbol)
    offset, = [pos for pos, name, kind in refs if (name, kind) == (symbol, 20)]
    site = caller + offset - 1
    if offset + 4 != len(code) or code[offset - 1] != 0xe9:
        raise ValueError('Expected one terminal REL32 jump from Gfx_InitPrimitiveState')
    op, delta = struct.unpack('<Bi', pe.get_data(site - base, 5))
    if op != 0xe9 or site + 5 + delta != entry:
        raise ValueError('The linked tail jump misses the named initializer')
    return dict(leaf_rva=entry - base, caller_rva=caller - base, tail_rva=site - base,
                call_targets=calls, data_targets=data)


if __name__ == '__main__':
    with patch.object(leaf, 'check_linked_call', check_tail):
        leaf.run('named-init-v1', OWNER, OWNER, '_Gfx_InitPrimitiveState',
                 Path(__file__).with_name('caller.c'), NamedInitOracle(ROOT),
                 {'negative': ('packet[2] = 4095;', '4095', '4094')},
                 emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA)
