"""Replay the default batch and verify the iterator's indirect dispatch in the native link."""
from pathlib import Path
import sys
from unittest.mock import patch

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import port_leaf_contract as leaf
from lisa_default_batch.oracle import DATA, ENTRY, Oracle
from lisa_left_clamp import native_binding  # installs production packet-loop binding
from lisa_visible_submeshes.dispatch import CALLER, check
from matching_core import Coff
from table_init.contract import CANDIDATE, digest
from vendor_runtime import game_map
from windows_tracking import load_target

OWNER = 'decomp/src/lisa3d.c'
SYMBOL = '_Lisa_EmitDefaultTexturedBatch'


def check_native(image, map_path, function, caller_obj, caller_symbol, symbol, calls, data, runtime):
    assert caller_symbol == CALLER and symbol == SYMBOL and not calls and not runtime
    names = game_map(map_path.read_text())
    linked = pefile.PE(str(image), fast_load=True)
    base, address = linked.OPTIONAL_HEADER.ImageBase, names[symbol]['address']
    assert names[symbol]['owner'].lower() == 'lisa3d.obj'
    body = leaf.bind_body(function, address, {}, {n: names[n]['address'] for n in data})
    assert linked.get_data(address - base, len(body)) == body
    _, original = load_target(ROOT)
    result = check(ROOT, pefile.PE(data=original, fast_load=True), linked, names, caller_obj)
    assert result['retail_slots'][17] == ENTRY and result['linked_slots'][17] == address
    return dict(leaf_rva=address - base, leaf_body_sha256=digest(body), **result)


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
        leaf.run('lisa-default-batch-v1', OWNER, OWNER, CALLER, Path(__file__).with_name('caller.c'),
                 Oracle(ROOT), {'negative': ('depth -= (material == 210) ? 84 : 92;', '84', '92')},
                 emulated_entry=CANDIDATE, data_targets=DATA)


if __name__ == '__main__':
    main()
