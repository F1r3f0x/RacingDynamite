from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from import_thunks import relocated_operands
from menu_text_layout import LENGTH, TEXT, verify_pointer_sites
from windows_tracking import load_target


class MenuTextLayoutTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.pe = pefile.PE(data=cls.original)
        cls.expected = {}
        for site in relocated_operands(cls.pe):
            value = cls.pe.get_dword_at_rva(site)
            if TEXT <= value < TEXT + LENGTH:
                cls.expected[site] = value

    def test_original_pointer_sites(self):
        verify_pointer_sites(self.pe, TEXT, self.expected)
        self.assertEqual(self.expected[0x18441], 0x47d814)
        self.assertEqual(self.expected[0x61aa1], 0x47dab0)

    def test_swapped_consumer_targets(self):
        raw = bytearray(self.original)
        for site, other in ((0x18441, 0x61aa1), (0x61aa1, 0x18441)):
            struct.pack_into('<I', raw, self.pe.get_offset_from_rva(site), self.expected[other])
        with self.assertRaisesRegex(ValueError, 'pointer targets'):
            verify_pointer_sites(pefile.PE(data=bytes(raw)), TEXT, self.expected)

    def test_missing_message_relocation(self):
        entry = next(entry for block in self.pe.DIRECTORY_ENTRY_BASERELOC for entry in block.entries
                     if entry.rva == 0x7dfe8 and entry.type == 3)
        raw = bytearray(self.original)
        struct.pack_into('<H', raw, entry.struct.get_file_offset(), 0)
        with self.assertRaisesRegex(ValueError, 'pointer targets'):
            verify_pointer_sites(pefile.PE(data=bytes(raw)), TEXT, self.expected)
