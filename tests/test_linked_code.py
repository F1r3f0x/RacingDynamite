"""Reject dropped or altered compiled code without guessing private link addresses."""
import json
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace as NS
import unittest
from unittest.mock import patch
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from linked_code import audit, check_imports, placement, read_map, section_bases, verify_function
from test_link_production import code_object


class LinkedCodeTests(unittest.TestCase):
    def fixture(self, code=b'\xe8\x03\x00\x00\x00\xc3', refs=None, definitions=None):
        return NS(function=lambda name: (code, [(1, '_target', 20)] if refs is None else refs),
                  symbols={} if definitions is None else definitions, sections=[dict(size=8)])

    def test_whole_function_and_rel32_addend(self):
        obj = self.fixture()
        expected = b'\xe8' + struct.pack('<I', 0x402000 + 3 - 0x401005) + b'\xc3'
        result = verify_function(obj, '_f', expected, 0x401000,
                                 {'_target': dict(address=0x402000)}, {}, {})
        self.assertEqual(result['state'], 'verified')
        for index in (0, 1, 5):
            changed = bytearray(expected)
            changed[index] ^= 1
            with self.subTest(index=index), self.assertRaisesRegex(ValueError, 'differs'):
                verify_function(obj, '_f', changed, 0x401000,
                                {'_target': dict(address=0x402000)}, {}, {})
        with self.assertRaisesRegex(ValueError, 'length'):
            verify_function(obj, '_f', expected[:-1], 0x401000, {}, {}, {})

    def test_dir32_absolute_binding_and_conflict(self):
        obj = self.fixture(b'\x64\xa1\x04\x00\x00\x00', [(2, '__except_list', 6)])
        result = verify_function(obj, '_f', b'\x64\xa1\x04\x00\x00\x00', 0x401000,
                                 {}, {}, {'__except_list': 0})
        self.assertEqual(result['state'], 'verified')
        with self.assertRaisesRegex(ValueError, 'conflict'):
            verify_function(obj, '_f', b'\x64\xa1\x04\x00\x00\x00', 0x401000,
                            {'__except_list': dict(address=4)}, {}, {'__except_list': 0})

    def test_private_binding_requires_independent_section_anchor(self):
        definitions = {0: dict(name='_private', section=1, value=4)}
        obj = self.fixture(b'\xa1\x02\x00\x00\x00', [(1, '_private', 6)], definitions)
        linked = b'\xa1' + struct.pack('<I', 0x403006)
        self.assertEqual(verify_function(obj, '_f', linked, 0x401000, {}, {1: 0x403000}, {})['state'], 'verified')
        result = verify_function(obj, '_f', linked, 0x401000, {}, {}, {})
        self.assertEqual(result['state'], 'blocked')
        self.assertEqual(result['unresolved'], [dict(offset=1, symbol='_private')])
        changed = b'\xa2' + linked[1:]
        with self.assertRaisesRegex(ValueError, 'differs'):
            verify_function(obj, '_f', changed, 0x401000, {}, {}, {})
        obj.symbols[1] = dict(definitions[0])
        self.assertEqual(verify_function(obj, '_f', linked, 0x401000, {}, {1: 0x403000}, {})['state'], 'blocked')

    def test_invalid_relocations_rejected(self):
        for refs in ([(1, '_target', 99)], [(4, '_target', 6)],
                     [(1, '_target', 6), (2, '_other', 6)]):
            with self.subTest(refs=refs), self.assertRaises(ValueError):
                verify_function(self.fixture(refs=refs), '_f', b'\xe8\x03\0\0\0\xc3', 0x401000, {}, {}, {})

    def test_conflicting_public_section_anchors_rejected(self):
        obj = self.fixture(definitions={0: dict(name='_a', section=1, value=0),
                                        1: dict(name='_b', section=1, value=4)})
        self.assertEqual(section_bases(obj, {'_a': dict(address=100), '_b': dict(address=104)}), {1: 100})
        with self.assertRaisesRegex(ValueError, 'Conflicting'):
            section_bases(obj, {'_a': dict(address=100), '_b': dict(address=105)})

    def test_map_ambiguity_and_placement_fail_closed(self):
        line = ' 0001:00000000 _test 00401000 f alpha.obj'
        record = read_map(line)['_test']
        with self.assertRaisesRegex(ValueError, 'Ambiguous'):
            read_map(line + '\n' + line.replace('00401000', '00401001'))
        image = NS(OPTIONAL_HEADER=NS(ImageBase=0x400000),
                   sections=[NS(VirtualAddress=0x1000, Misc_VirtualSize=1, SizeOfRawData=512)],
                   get_data=lambda rva, size: b'\xc3'[:size])
        self.assertEqual(placement(image, '_test', record, 1, 'alpha.obj'), b'\xc3')
        for changes, size in ((dict(owner='beta.obj'), 1), (dict(segment=2), 1),
                              (dict(address=0x401001), 1), (dict(function=False), 1), ({}, 2)):
            with self.subTest(changes=changes, size=size), self.assertRaises(ValueError):
                placement(image, '_test', dict(record, **changes), size, 'alpha.obj')
        image.get_data = lambda rva, size: b''
        with self.assertRaisesRegex(ValueError, 'Incomplete'):
            placement(image, '_test', record, 1, 'alpha.obj')

    def test_actual_coff_function_cannot_be_discarded_or_changed(self):
        with tempfile.TemporaryDirectory() as temp:
            p = Path(temp)
            obj, image, linkmap = p/'alpha.obj', p/'candidate.exe', p/'link.map'
            obj.write_bytes(code_object())
            image.write_bytes(b'fixture')
            pe = NS(FILE_HEADER=NS(Machine=0x14c), OPTIONAL_HEADER=NS(Magic=0x10b, ImageBase=0x400000),
                    sections=[NS(VirtualAddress=0x1000, Misc_VirtualSize=1, SizeOfRawData=512)],
                    get_data=lambda rva, size: b'\xc3')
            with patch('linked_code.pefile.PE', return_value=pe):
                linkmap.write_text(' 0001:00000000 _test 00401000 f alpha.obj\n')
                result = audit({'alpha.c': obj}, image, linkmap)
                self.assertEqual((result['retained_functions'], result['verified_functions']), (1, 1))
                self.assertFalse(result['exact_executable_equality'])
                linkmap.write_text(' 0001:00000000 _other 00401000 f alpha.obj\n')
                with self.assertRaisesRegex(ValueError, 'discarded'):
                    audit({'alpha.c': obj}, image, linkmap)
                linkmap.write_text(' 0001:00000000 _test 00401000 f alpha.obj\n')
                pe.get_data = lambda rva, size: b'\xcc'
                with self.assertRaisesRegex(ValueError, 'differs'):
                    audit({'alpha.c': obj}, image, linkmap)

    def test_import_lookup_multiset_includes_duplicate_and_ordinal_counts(self):
        recipe = dict(descriptors=[dict(dll='Kernel32.dll', imports=[dict(name='MoveFileA', ordinal=None),
                                                                    dict(name=None, ordinal=2)])])
        imports = [NS(name=b'MoveFileA', ordinal=None), NS(name=None, ordinal=2)]
        pe = NS(DIRECTORY_ENTRY_IMPORT=[NS(dll=b'KERNEL32.dll', imports=imports)])
        with patch('linked_code.pefile.PE', return_value=pe):
            self.assertEqual(check_imports('unused', recipe)['imports'], 2)
            imports.append(imports[0])
            with self.assertRaisesRegex(ValueError, 'multiset'):
                check_imports('unused', recipe)
            imports.pop()
            imports.pop()
            with self.assertRaisesRegex(ValueError, 'multiset'):
                check_imports('unused', recipe)


if __name__ == '__main__':
    unittest.main()
