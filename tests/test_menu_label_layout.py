from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from menu_label_layout import CODE, PARTS, STRING_FORMAT_USERS, verify_linked, verify_string_format
from windows_tracking import load_target


class MenuLabelLayoutTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original)
        cls.symbols = {
            name: dict(address=va, owner=owner, function=False)
            for name, owner, va in (*PARTS, ('_g_menuKeyNames', 'menu.obj', 0x493320),
                                    ('_g_menuConfigurationData', 'menu.obj', 0x47eae0))
        }
        for name, (owner, rva, _) in CODE.items():
            cls.symbols[name] = dict(address=0x400000 + rva, owner=owner, function=True)

    def test_original_references(self):
        result = verify_linked(self.original, self.original, self.symbols)
        self.assertEqual(result['verified_pointers'], 1788)

    def test_allocator_using_another_valid_label(self):
        candidate = bytearray(self.original)
        struct.pack_into('<I', candidate, self.image.get_offset_from_rva(0x5ad60), 0x491f74)
        with self.assertRaisesRegex(ValueError, 'consumers or targets'):
            verify_linked(self.original, bytes(candidate), self.symbols)

    def test_modified_padding(self):
        candidate = bytearray(self.original)
        candidate[self.image.get_offset_from_rva(0x91f8b)] = 1
        with self.assertRaisesRegex(ValueError, 'label bytes'):
            verify_linked(self.original, bytes(candidate), self.symbols)

    def format_symbols(self):
        symbols = {name: dict(address=0x400000 + rva, owner=owner, function=True)
                   for name, (owner, rva, _) in STRING_FORMAT_USERS.items()}
        symbols['_g_logStringFormat'] = dict(address=0x4920e8, owner='log.obj', function=False)
        return symbols

    def test_shared_string_format_has_all_original_readers(self):
        result = verify_string_format(self.original, self.original, self.format_symbols())
        self.assertEqual(result['pushes'], 43)
        self.assertEqual(result['linked_operand_rvas'], result['original_operand_rvas'])

    def test_shared_string_format_rejects_changed_push_or_following_zero(self):
        for rva, value in ((0x411ac, 0xb8), (0x920eb, 1)):
            with self.subTest(rva=rva):
                candidate = bytearray(self.original)
                candidate[self.image.get_offset_from_rva(rva)] = value
                with self.assertRaises(ValueError):
                    verify_string_format(self.original, bytes(candidate), self.format_symbols())
