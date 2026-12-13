from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from import_thunks import relocated_operands
from menu_key_layout import CALLBACKS, PARTS, verify_tables
from windows_tracking import load_target


class MenuKeyLayoutTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.raw = load_target()
        cls.image = pefile.PE(data=cls.raw)
        cls.sites = relocated_operands(cls.image)
        cls.symbols = {name: dict(address=va, owner='menu.obj', function=va < 0x470000)
                       for name, va in PARTS + CALLBACKS}

    def compare(self, raw):
        image = pefile.PE(data=raw)
        return verify_tables(self.image, image, self.symbols, self.sites, relocated_operands(image))

    def test_original_tables(self):
        self.assertEqual(self.compare(self.raw), (0, 348))

    def test_map_callback_and_alignment(self):
        for rva in (0x7dc7e, 0x7dd7e, 0x7df70, 0x7df84, 0x7dfc8, 0x7e558):
            with self.subTest(rva=rva):
                raw = bytearray(self.raw)
                raw[self.image.get_offset_from_rva(rva)] ^= 1
                with self.assertRaises(ValueError):
                    self.compare(bytes(raw))

    def test_missing_driver_name_relocation(self):
        raw = bytearray(self.raw)
        entry = next(e for block in self.image.DIRECTORY_ENTRY_BASERELOC for e in block.entries
                     if e.type == 3 and e.rva == 0x7e588)
        struct.pack_into('<H', raw, entry.struct.get_file_offset(), 0)
        with self.assertRaisesRegex(ValueError, 'relocations'):
            self.compare(bytes(raw))
