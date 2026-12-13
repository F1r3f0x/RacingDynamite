from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from vga_driver_data import inspect, verify_linked
from windows_tracking import load_target


class VgaDriverDataTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.pe = pefile.PE(data=cls.original)
        cls.section, cls.base, _ = inspect(cls.original, 0x7e560)
        cls.symbols = {
            name: dict(segment=cls.section, offset=offset, address=cls.base+offset, owner=owner, function=False)
            for name, offset, owner in (('_g_vgaRegisterTables', 0x50, 'color.obj'),
                                        ('_g_tableOfSquares', 0x67c, 'color.obj'),
                                        ('_g_menuExtraTextStorage', 0x680, 'menu.obj'),
                                        ('_g_defaultDriverNames', 0x2560, 'menu.obj'))
        }

    def test_original_and_altered_data(self):
        self.assertEqual(verify_linked(self.original, self.original, self.symbols)['file_bytes'], 0x660)
        for rva in (0x7c04c, 0x7c050, 0x7c058, 0x7c17c, 0x7c67c, 0x7c680, 0x7e560):
            with self.subTest(rva=rva):
                raw = bytearray(self.original)
                raw[self.pe.get_offset_from_rva(rva)] ^= 1
                with self.assertRaises(ValueError):
                    verify_linked(self.original, bytes(raw), self.symbols)

    def test_pointer_table_requires_every_relocation(self):
        entry = next(e for block in self.pe.DIRECTORY_ENTRY_BASERELOC for e in block.entries
                     if e.rva == 0x7e588 and e.type == 3)
        raw = bytearray(self.original)
        struct.pack_into('<H', raw, entry.struct.get_file_offset(), 0)
        with self.assertRaisesRegex(ValueError, 'HIGHLOW'):
            inspect(bytes(raw), 0x7e560)
