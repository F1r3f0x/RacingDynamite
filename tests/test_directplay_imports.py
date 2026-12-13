"""Original ordinal/thunk binding guards; native librarian checks run separately."""
import copy
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from build_directplay_imports import archive_members, definition_text, resolve_bindings
from windows_tracking import ROOT, load_target, pe_inventory


class DirectPlayImportTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.recipe = json.loads((ROOT / 'decomp/imports.json').read_text())
        cls.definitions = json.loads((ROOT / 'decomp/matching.json').read_text())['global_symbols']

    def resolve(self, recipe=None, definitions=None, original=None):
        return resolve_bindings(recipe or self.recipe, definitions or self.definitions,
                                original or self.original)

    def test_original_call_thunk_and_ordinal_chain(self):
        bindings = self.resolve()
        self.assertEqual([(b['symbol'], b['ordinal'], b['argument_bytes']) for b in bindings],
                         [('_DirectPlayCreate@12', 1, 12), ('_DirectPlayEnumerate@8', 2, 8)])
        self.assertEqual([b['iat_va'] for b in bindings], [0x64c2b0, 0x64c2ac])
        text = definition_text(bindings)
        self.assertEqual(text.count('NONAME'), 2)
        self.assertIn('LIBRARY DPLAYX.dll', text)

    def test_other_directplay_dll_is_not_a_replacement(self):
        recipe = copy.deepcopy(self.recipe)
        next(d for d in recipe['descriptors'] if d['dll'].upper() == 'DPLAYX.DLL')['dll'] = 'DPLAY.DLL'
        with self.assertRaisesRegex(ValueError, 'DPLAYX'):
            self.resolve(recipe=recipe)

    def test_ordinal_import_cannot_be_replaced_with_inferred_name(self):
        recipe = copy.deepcopy(self.recipe)
        descriptor = next(d for d in recipe['descriptors'] if d['dll'].upper() == 'DPLAYX.DLL')
        descriptor['imports'][0]['name'] = 'DirectPlayEnumerate'
        with self.assertRaisesRegex(ValueError, 'unnamed ordinals'):
            self.resolve(recipe=recipe)

    def test_wrong_ordinal_rejected(self):
        recipe = copy.deepcopy(self.recipe)
        descriptor = next(d for d in recipe['descriptors'] if d['dll'].upper() == 'DPLAYX.DLL')
        descriptor['imports'][0]['ordinal'] = 3
        with self.assertRaisesRegex(ValueError, 'ordinal set'):
            self.resolve(recipe=recipe)

    def test_neighbor_thunk_cannot_be_bound_to_source_symbol(self):
        definitions = copy.deepcopy(self.definitions)
        definitions['_DirectPlayEnumerate@8']['va'] = definitions['_DirectPlayCreate@12']['va']
        with self.assertRaisesRegex(ValueError, 'wrong ordinal IAT'):
            self.resolve(definitions=definitions)

    def test_original_caller_is_required(self):
        raw = bytearray(self.original)
        _, sections = pe_inventory(raw)
        section = next(s for s in sections if s['rva'] <= 0x5a696 < s['rva'] + s['raw_size'])
        offset = section['raw_offset'] + 0x5a696 - section['rva']
        raw[offset] = 0x90
        with self.assertRaisesRegex(ValueError, 'caller'):
            self.resolve(original=raw)

    def test_definition_rejects_dll_or_cleanup_change(self):
        bindings = self.resolve()
        bindings[0]['argument_bytes'] = 8
        with self.assertRaisesRegex(ValueError, 'bindings'):
            definition_text(bindings)
        bindings = self.resolve()
        bindings[0]['dll'] = 'DPLAY.DLL'
        with self.assertRaisesRegex(ValueError, 'DLL identity'):
            definition_text(bindings)

    def test_archive_truncation_is_not_silently_ignored(self):
        for raw in (b'', b'!<arch>\nshort', b'!<arch>\n' + b' ' * 60):
            with self.assertRaises(ValueError):
                list(archive_members(raw))


if __name__ == '__main__':
    unittest.main()
