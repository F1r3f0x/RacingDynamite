"""Bind the complete tested leaf, real caller and all 24 initialized dispatch entries."""
import json
import struct

import pefile
from lisa_left_clamp import native_binding
import port_leaf_contract as leaf
from matching_core import Coff
from port_records import ROOT
from vendor_runtime import game_map
from windows_tracking import load_target
from oracle import SPECS, BASE, CALLER, CALLER_SIZE, CALLER_SHA
from table_init.contract import digest

_check = leaf.check_linked_call


def indirect(image, map_path, function, caller_obj, caller_symbol, symbol,
             targets, data_targets, runtime):
    matching = [(rva, spec) for rva, spec in SPECS.items() if '_'+spec[0] == symbol]
    if not matching:
        return _check(image, map_path, function, caller_obj, caller_symbol, symbol,
                      targets, data_targets, runtime)
    assert len(matching) == 1 and caller_symbol == '_Lisa_RenderVisibleSubmeshes'
    assert not targets and not runtime
    rva, spec = matching[0]
    _, original = load_target(ROOT)
    reference = pefile.PE(data=original)
    assert digest(reference.get_data(CALLER-BASE, CALLER_SIZE)) == CALLER_SHA
    assert reference.get_data(0x4c27b, 10) == bytes.fromhex('0fbe28ff14ade0c84900')
    names = game_map(map_path.read_text())
    p = pefile.PE(str(image), fast_load=True)
    base = p.OPTIONAL_HEADER.ImageBase
    address = names[symbol]['address']
    caller_address = names[caller_symbol]['address']
    table = names['_g_lisaScenePolygonDispatch']['address']
    assert all(names[n]['owner'].lower() == 'lisa3d.obj' for n in
               (symbol, caller_symbol, '_g_lisaScenePolygonDispatch'))
    code = leaf.bind_body(function, address, {}, {n:names[n]['address'] for n in data_targets})
    assert p.get_data(address-base, len(code)) == code

    caller = Coff(caller_obj).function(caller_symbol)
    calls = {n:names[n]['address'] for _,n,kind in caller[1] if kind == 20}
    data = {n:names[n]['address'] for _,n,kind in caller[1] if kind == 6}
    assert {kind for _,_,kind in caller[1]} <= {6,20}
    full_caller = leaf.bind_body(caller, caller_address, calls, data)
    assert len(full_caller) == CALLER_SIZE
    assert p.get_data(caller_address-base, len(full_caller)) == full_caller
    sites = [off for off,n,kind in caller[1]
             if n == '_g_lisaScenePolygonDispatch' and kind == 6]
    assert len(sites) == 1
    off = sites[0]
    assert caller[0][off-6:off] == bytes.fromhex('0fbe28ff14ad')
    assert struct.unpack_from('<I', full_caller, off)[0] == table

    baseline = {BASE+r['rva']:'_'+r['symbol'] for r in
                map(json.loads,(ROOT/'tracking/baseline.jsonl').read_text().splitlines())}
    old_entries = struct.unpack('<24I', reference.get_data(0x9c8e0,96))
    actual = struct.unpack('<24I', p.get_data(table-base,96))
    assert actual == tuple(names[baseline[value]]['address'] for value in old_entries)
    assert old_entries[spec[2]] == BASE+rva and actual[spec[2]] == address
    return dict(leaf_rva=address-base, caller_rva=caller_address-base,
                call_rva=caller_address+off-3-base, call_rvas=[caller_address+off-3-base],
                call_kind='signed-opcode-indirect-dispatch', dispatch_rva=table-base,
                dispatch_slot=spec[2], initialized_dispatch_entries=24,
                caller_body_sha256=digest(full_caller),
                call_targets={}, data_targets={n:names[n]['address']-base for n in data_targets},
                runtime_providers={})


leaf.check_linked_call = indirect
