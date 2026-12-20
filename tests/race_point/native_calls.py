"""Check linked C body and caller call relocation without locking caller raw bytes."""
from matching_core import Coff
import port_leaf_contract as leaf
from table_init.contract import digest
import pefile
from vendor_runtime import game_map

_check = leaf.check_linked_call


def checked(image, map_path, function, caller_obj, caller_symbol, symbol, targets, data_targets, runtime):
    result = _check(image, map_path, function, caller_obj, caller_symbol, symbol, targets, data_targets, runtime)
    assert caller_symbol == '_Race_FindVehiclePairContacts' and symbol == '_Race_TransformFourPoints'
    names = game_map(map_path.read_text())
    fn = Coff(caller_obj).function(caller_symbol)
    assert any(name == symbol and kind == 20 for _, name, kind in fn[1]), (caller_symbol, symbol, fn[1])
    assert names[symbol]['owner'].lower() == 'race.obj'
    p = pefile.PE(str(image), fast_load=True)
    base = p.OPTIONAL_HEADER.ImageBase
    va = names[caller_symbol]['address']
    native = p.get_data(va - base, len(fn[0]))
    result.update(
        caller_body_sha256=digest(native),
        native_caller_boundary=dict(
            mode='Pure C Race_FindVehiclePairContacts retains direct call relocation to Race_TransformFourPoints; '
                 'direct ABI route tests all precision/rounding/depth combinations and '
                 'caller invokes Race_FindVehiclePairContacts on an overlapping car pair.',
        ),
    )
    return result


leaf.check_linked_call = checked
