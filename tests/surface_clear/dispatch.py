"""Verify a native surface body and its installed indirect caller."""

import struct

import pefile

from matching_core import Coff
from port_leaf_contract import bind_body
from vendor_runtime import game_map


def check_dispatch(image, map_path, function, installer_owner, installer_symbol, symbol,
                   targets, data_targets, runtime, *, wrapper_name, wrapper_object, slot_name, opcode):
    """Bind the tested body, installer publication and actual indirect caller."""
    pe = pefile.PE(str(image), fast_load=True)
    names = game_map(map_path.read_text())
    base = pe.OPTIONAL_HEADER.ImageBase
    primitive = names[symbol]['address'] - base
    install = names[installer_symbol]['address'] - base
    caller = names[wrapper_name]['address'] - base
    slot = names[slot_name]['address']
    calls = {name: names[name]['address'] for name in targets}
    body = bind_body(function, base + primitive, calls, {name: names[name]['address'] for name in data_targets})
    if pe.get_data(primitive, len(body)) != body:
        raise ValueError('Surface routine body differs from the measured owner')

    code, refs = Coff(installer_owner).function(installer_symbol)
    offset, = [pos for pos, name, kind in refs if (name, kind) == (symbol, 6)]
    if (offset < 6 or (offset - 4, slot_name, 6) not in refs or code[offset - 6:offset - 4] != b'\xC7\x05'
            or pe.get_data(install + offset - 6, 10) != b'\xC7\x05' + struct.pack('<II', slot, base + primitive)):
        raise ValueError('Installed surface slot does not point to the checked function')

    wrapper = Coff(image.with_name(wrapper_object).read_bytes())
    code, refs = wrapper.function(wrapper_name)
    offset, = [pos for pos, name, kind in refs if (name, kind) == (slot_name, 6)]
    if (offset < 2 or code[offset - 2:offset] != opcode
            or pe.get_data(caller + offset - 2, 6) != opcode + struct.pack('<I', slot)):
        raise ValueError('Surface dispatch does not use the installed slot')
    return dict(leaf_rva=primitive, caller_rva=caller, call_rva=caller + offset - 2,
                installer_rva=install, slot_rva=slot - base)
