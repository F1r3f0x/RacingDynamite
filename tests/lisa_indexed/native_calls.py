"""Bind the complete tested leaf, real caller and all 24 initialized dispatch entries."""
import pefile
from lisa_left_clamp import native_binding
import port_leaf_contract as leaf
from lisa_visible_submeshes.dispatch import check
from port_records import ROOT
from vendor_runtime import game_map
from windows_tracking import load_target
from oracle import SPECS, BASE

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
    names = game_map(map_path.read_text())
    p = pefile.PE(str(image), fast_load=True)
    base = p.OPTIONAL_HEADER.ImageBase
    address = names[symbol]['address']
    assert names[symbol]['owner'].lower() == 'lisa3d.obj'
    code = leaf.bind_body(function, address, {}, {n:names[n]['address'] for n in data_targets})
    assert p.get_data(address-base, len(code)) == code

    dispatch = check(ROOT, reference, p, names, caller_obj)
    old_entries, actual = (dispatch.pop(k) for k in ('retail_slots', 'linked_slots'))
    assert old_entries[spec[2]] == BASE+rva and actual[spec[2]] == address
    return dict(leaf_rva=address-base, call_rvas=[dispatch['call_rva']],
                call_kind='signed-opcode-indirect-dispatch', dispatch_slot=spec[2],
                call_targets={}, data_targets={n:names[n]['address']-base for n in data_targets},
                runtime_providers={}, **dispatch)


leaf.check_linked_call = indirect
