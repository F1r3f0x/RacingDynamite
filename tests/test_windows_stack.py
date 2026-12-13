from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from windows_stack import SECTION, section_rva
from windows_tracking import load_target


class StackSectionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        pe = pefile.PE(data=cls.original)
        cls.section = next(s for s in pe.sections if s.Name == SECTION)

    def test_authenticated_extent(self):
        self.assertEqual(section_rva(self.original), 0x24d000)

    def test_file_backing_flags_and_last_byte(self):
        for field, replacement in [('SizeOfRawData', 0), ('Misc_VirtualSize', 1),
                                   ('Characteristics', 0xc0000080)]:
            with self.subTest(field=field):
                image = bytearray(self.original)
                struct.pack_into('<I', image, self.section.get_field_absolute_offset(field), replacement)
                with self.assertRaises(ValueError):
                    section_rva(bytes(image))
        image = bytearray(self.original)
        image[self.section.PointerToRawData + 511] = 1
        with self.assertRaises(ValueError):
            section_rva(bytes(image))
