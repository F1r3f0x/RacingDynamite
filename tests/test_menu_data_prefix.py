from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from menu_data_prefix import inspect
from windows_tracking import load_target


class MenuDataPrefixTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original)

    def test_original_and_changed_file_bytes(self):
        self.assertEqual(inspect(self.original)[1:], (0x7c000, 0x47c000))
        for offset in (0x2c, 0x30, 0x34, 0x40, 0x43, 0x44, 0x48):
            with self.subTest(offset=offset):
                changed = bytearray(self.original)
                changed[self.image.get_offset_from_rva(0x7c000 + offset)] ^= 1
                with self.assertRaisesRegex(ValueError, 'bytes'):
                    inspect(bytes(changed))

    def test_unexpected_pointer_relocation(self):
        entry = next(e for block in self.image.DIRECTORY_ENTRY_BASERELOC for e in block.entries
                     if e.rva == 0x7c004 and e.type == 3)
        changed = bytearray(self.original)
        struct.pack_into('<H', changed, entry.struct.get_file_offset(), 0x3030)
        with self.assertRaisesRegex(ValueError, 'relocation'):
            inspect(bytes(changed))
