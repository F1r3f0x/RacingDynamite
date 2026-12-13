from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from menu_startup_layout import verify_linked
from windows_tracking import load_target


class MenuStartupTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.raw = load_target()
        cls.pe = pefile.PE(data=cls.raw)
        cls.symbols = {
            name: dict(address=va, owner='menu.obj', function=va < 0x470000)
            for name, va in (('_g_menuStartupTables', 0x47dc30), ('_g_menuExtraTextStorage', 0x47c680),
                             ('_g_menuCheatStrings', 0x47df88), ('_g_menuResourceTrackNames', 0x47dfa8),
                             ('_Menu_Tick', 0x402c00), ('_Menu_InitAudio', 0x403bc0),
                             ('_Menu_FlipScreen', 0x403da0))
        }

    def test_authenticated_layout(self):
        report = verify_linked(self.raw, self.raw, self.symbols)
        self.assertEqual(report['verified_bytes'], 407)
        self.assertEqual(report['shared_flag_operands'], 4)

    def test_startup_byte_and_pointer_corruption(self):
        for rva in (0x7dc28, 0x7dc2e, 0x7dc48, 0x7dc4c, 0x7dc58, 0x7dfa0, 0x7dfc4, 0x355f, 0x3cda):
            with self.subTest(rva=rva):
                raw = bytearray(self.raw)
                raw[self.pe.get_offset_from_rva(rva)] ^= 1
                with self.assertRaises(ValueError):
                    verify_linked(self.raw, bytes(raw), self.symbols)

    def test_missing_track_name_relocation(self):
        raw = bytearray(self.raw)
        entry = next(e for block in self.pe.DIRECTORY_ENTRY_BASERELOC for e in block.entries
                     if e.type == 3 and e.rva == 0x7dfa8)
        struct.pack_into('<H', raw, entry.struct.get_file_offset(), 0)
        with self.assertRaisesRegex(ValueError, 'relocation'):
            verify_linked(self.raw, bytes(raw), self.symbols)
