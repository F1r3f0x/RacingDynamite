"""Semantic import-section reconstruction, correspondence and provenance guards."""
import copy
import json
from pathlib import Path
import shutil
import struct
import sys
import tempfile
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from windows_imports import derive, render, check_bindings, validate, verify_linked_layout
from windows_tracking import ROOT, load_target


class ImportRecipeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.target, cls.data = load_target()
        cls.recipe = derive(cls.data)

    def test_entire_original_noncode_section_roundtrip(self):
        section = self.recipe['section']
        expected = self.data[section['raw_offset']:section['raw_offset'] + section['raw_size']]
        self.assertEqual(render(self.recipe), expected)
        entries = [i for d in self.recipe['descriptors'] for i in d['imports']]
        self.assertEqual(len(entries), 114)
        self.assertEqual(sum(i['name'] is None for i in entries), 2)
        self.assertEqual([i['ordinal'] for i in entries if i['name'] is None], [2, 1])

    def test_link_checks_both_tables_in_order_and_directory_offsets(self):
        self.assertTrue(verify_linked_layout(self.data, self.recipe)['original_iat_placement_verified'])
        desc = self.recipe['descriptors'][0]
        section = self.recipe['section']
        for keys in [('lookup_rva',), ('lookup_rva', 'iat_rva')]:
            changed = bytearray(self.data)
            for key in keys:
                offset = section['raw_offset'] + desc[key] - section['rva']
                a, b = struct.unpack_from('<II', changed, offset)
                struct.pack_into('<II', changed, offset, b, a)
            with self.subTest(keys=keys), self.assertRaises(ValueError):
                verify_linked_layout(bytes(changed), self.recipe)
        shifted = copy.deepcopy(self.recipe)
        shifted['iat_directory']['rva'] += 4
        with self.assertRaisesRegex(ValueError, 'directory placement'):
            verify_linked_layout(self.data, shifted)

    def test_link_refuses_moved_name_records_and_modified_padding(self):
        recipe = copy.deepcopy(self.recipe)
        recipe['descriptors'][0]['name_rva'] += 2
        with self.assertRaises(ValueError):
            verify_linked_layout(self.data, recipe)
        section = self.recipe['section']
        changed = bytearray(self.data)
        changed[section['raw_offset'] + section['raw_size'] - 1] ^= 1
        with self.assertRaisesRegex(ValueError, 'Complete linked import section'):
            verify_linked_layout(bytes(changed), self.recipe)

    def test_iat_pointer_cannot_be_bound_to_neighbor_or_code(self):
        entry = next(i for d in self.recipe['descriptors'] for i in d['imports']
                     if i['name'] == 'mciSendStringA')
        address = self.recipe['image_base'] + entry['iat_rva']
        name = '__imp__mciSendStringA@16'
        self.assertEqual(check_bindings(self.recipe, {name: dict(va=address)}), 1)
        for wrong in (address + 4, 0x478000):
            with self.assertRaisesRegex(ValueError, 'IAT slot'):
                check_bindings(self.recipe, {name: dict(va=wrong)})

    def test_same_name_in_two_dlls_is_ambiguous(self):
        recipe = copy.deepcopy(self.recipe)
        descriptor = copy.deepcopy(next(d for d in recipe['descriptors'] if d['dll'] == 'WINMM.dll'))
        descriptor['dll'] = 'other.dll'
        recipe['descriptors'].append(descriptor)
        with self.assertRaisesRegex(ValueError, 'ambiguous'):
            check_bindings(recipe, {'__imp__mciSendStringA@16': dict(va=0)})

    def test_executable_or_out_of_section_recipe_refused(self):
        recipe = copy.deepcopy(self.recipe)
        recipe['section']['characteristics'] |= 0x20000000
        with self.assertRaisesRegex(ValueError, 'non-executable'):
            render(recipe)
        recipe = copy.deepcopy(self.recipe)
        recipe['descriptors'][0]['name_rva'] = 0x1000
        with self.assertRaisesRegex(ValueError, 'file-backed'):
            render(recipe)

    def test_conflicting_layout_refused(self):
        recipe = copy.deepcopy(self.recipe)
        recipe['descriptors'][0]['name_rva'] = recipe['import_directory']['rva']
        with self.assertRaisesRegex(ValueError, 'Conflicting'):
            render(recipe)

    def test_authentication_detects_recipe_edit(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / 'decomp').mkdir()
            binary = root / self.target['binary']
            binary.parent.mkdir(parents=True)
            binary.write_bytes(self.data)
            shutil.copy2(ROOT / 'decomp/target.json', root / 'decomp/target.json')
            (root / 'decomp/matching.json').write_text('{"global_symbols":{}}')
            recipe = copy.deepcopy(self.recipe)
            recipe['descriptors'][0]['imports'][0]['hint'] ^= 1
            path = root / 'decomp/imports.json'
            path.write_text(json.dumps(recipe))
            with self.assertRaisesRegex(ValueError, 'authenticated target'):
                validate(root)
            path.write_text(json.dumps(self.recipe))
            self.assertEqual(validate(root)['section_bytes'], 3584)


if __name__ == '__main__':
    unittest.main()
