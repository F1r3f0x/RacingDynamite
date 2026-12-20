"""Bind both measured C leaves and verify coordinator call relocations without locking raw bytes."""
from matching_core import Coff
from port_leaf_contract import bind_body
import port_leaf_contract as leaf
from vendor_runtime import game_map
from port_records import ROOT
from oracle import SPECS, Oracle, CONSTANTS
from table_init.contract import digest
import pefile

_check = leaf.check_linked_call


def checked(image, map_path, function, caller_obj, caller_symbol, symbol, targets, data_targets, runtime):
    result = _check(image, map_path, function, caller_obj, caller_symbol, symbol, targets, data_targets, runtime)
    assert caller_symbol == '_Race_StepPhysicsFrame' and symbol in ['_' + s[0] for s in SPECS.values()]
    names = game_map(map_path.read_text())
    p = pefile.PE(str(image), fast_load=True)
    base = p.OPTIONAL_HEADER.ImageBase
    caller = Coff(caller_obj).function(caller_symbol)
    callee_names = {n for _, n, k in caller[1] if k == 20}
    assert '_Race_UpdateCameraTracking' in callee_names and '_Race_HandleVehicleLanding' in callee_names
    owner = Coff((image.parent / 'race.obj').read_bytes())
    bodies = {}
    for rva, (name, size, sha) in SPECS.items():
        oracle = Oracle(ROOT, rva)
        fn = owner.function('_' + name)
        native = bind_body(fn, names['_' + name]['address'], {}, {n: names[n]['address'] for n in oracle.bindings})
        assert p.get_data(names['_' + name]['address'] - base, len(native)) == native and names['_' + name]['owner'].lower() == 'race.obj'
        bodies[hex(rva)] = dict(bytes=len(native), sha256=digest(native))
    for name, (va, bits) in CONSTANTS.items():
        at = names[name]['address'] - base
        s = p.get_section_by_rva(at)
        assert s and not s.Characteristics & 0x80000000 and p.get_data(at, 8) == bits
    full = p.get_data(names[caller_symbol]['address'] - base, len(caller[0]))
    result.update(
        caller_body_sha256=digest(full),
        compiled_leaf_bodies=bodies,
        native_caller_boundary=dict(
            mode='Pure C Race_StepPhysicsFrame retains direct call relocations to Race_UpdateCameraTracking and Race_HandleVehicleLanding; '
                 'direct two-call harness compares reference vs C leaves across all precision/rounding/depth/index cases.',
        ),
    )
    return result


leaf.check_linked_call = checked
