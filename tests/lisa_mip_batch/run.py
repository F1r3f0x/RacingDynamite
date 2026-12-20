"""Replay the mip-selecting batch and verify selector and iterator dispatch in the native link."""
from pathlib import Path
import sys
from unittest.mock import patch

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import port_leaf_contract as leaf
from lisa_left_clamp import native_binding  # installs production packet-loop binding
from lisa_mip_batch.oracle import DATA, ENTRY, SELECTOR_HASH, Oracle
from lisa_visible_submeshes.dispatch import CALLER, check
from matching_core import Coff
from table_init.contract import CANDIDATE, digest
from vendor_runtime import game_map
from windows_tracking import load_target

OWNER = 'decomp/src/lisa3d.c'
SYMBOL = '_Lisa_EmitMipTexturedBatch'
SELECTOR = '_Lisa_SelectScenePolygonHandlers'


def check_native(image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
    assert caller_symbol == CALLER and symbol == SYMBOL and not calls and not runtime
    names = game_map(map_path.read_text())
    linked = pefile.PE(str(image), fast_load=True)
    base, address = linked.OPTIONAL_HEADER.ImageBase, names[symbol]['address']
    assert names[symbol]['owner'].lower() == 'lisa3d.obj'
    body = leaf.bind_body(function, address, {}, {n: names[n]['address'] for n in data})
    assert linked.get_data(address - base, len(body)) == body
    _, original = load_target(ROOT)
    reference = pefile.PE(data=original, fast_load=True)
    assert digest(reference.get_data(0x4b480, 213)) == SELECTOR_HASH
    assert reference.get_data(0x4b52c, 10) == bytes.fromhex('c70524c9490010c64400')
    selector = Coff(caller_obj).function(SELECTOR)
    selector_address = names[SELECTOR]['address']
    selector_data = {n: names[n]['address'] for _, n, kind in selector[1] if kind == 6}
    assert symbol in selector_data and '_g_lisaScenePolygonDispatch' in selector_data
    selector_body = leaf.bind_body(selector, selector_address, {}, selector_data)
    assert linked.get_data(selector_address - base, len(selector_body)) == selector_body
    result = check(ROOT, reference, linked, names, caller_obj)
    return dict(leaf_rva=address - base, leaf_body_sha256=digest(body),
                selector_rva=selector_address - base, selector_body_sha256=digest(selector_body),
                retail_selector_store_rva=0x4b52c, **result)


def main():
    native = leaf.native

    def native_controls(output, variants, report, *args):
        image_path = Path(report['image'])
        owner_path = image_path.with_name('lisa3d.obj')
        raw = owner_path.read_bytes()
        assert digest(raw) == report['artifact_hashes'][str(owner_path)]
        assert Coff(raw).function(SYMBOL) == Coff(variants['candidate']).function(SYMBOL)
        with patch.object(leaf, 'check_linked_call', check_native):
            return native(output, variants, report, *args)

    with patch.object(leaf, 'native', native_controls):
        leaf.run('lisa-mip-batch-v1', OWNER, OWNER, CALLER, Path(__file__).with_name('caller.c'),
                 Oracle(ROOT),
                 {'negative': ('mip_index = ((int32_t)((uint32_t)screen_area << 2) <= uv_area) ? -3 : -4;',
                               '<= uv_area', '< uv_area')},
                 emulated_entry=CANDIDATE, data_targets=DATA)


if __name__ == '__main__':
    main()
