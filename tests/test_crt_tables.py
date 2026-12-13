from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from crt_tables import check_prefix, ORIGINAL_TARGETS
from windows_tracking import load_target


class CrtTablePlacementTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.pe = pefile.PE(data=cls.original)
        cls.section = next(s for s in cls.pe.sections if s.Name.rstrip(b'\0') == b'.data')

    def test_original_writable_prefix(self):
        self.assertEqual(check_prefix(self.original, ORIGINAL_TARGETS), 0x7c000)

    def test_permuted_callbacks_and_nonzero_terminator(self):
        for offset, value in [(4, ORIGINAL_TARGETS['Crt_InitStreamTable']), (40, 1)]:
            with self.subTest(offset=offset):
                raw = bytearray(self.original)
                struct.pack_into('<I', raw, self.section.PointerToRawData + offset, value)
                with self.assertRaisesRegex(ValueError, 'contents'):
                    check_prefix(bytes(raw), ORIGINAL_TARGETS)

    def test_callback_requires_highlow_relocation(self):
        entry = next(e for block in self.pe.DIRECTORY_ENTRY_BASERELOC for e in block.entries
                     if e.rva == self.section.VirtualAddress + 4 and e.type == 3)
        raw = bytearray(self.original)
        struct.pack_into('<H', raw, entry.struct.get_file_offset(), 4)
        with self.assertRaisesRegex(ValueError, 'relocations'):
            check_prefix(bytes(raw), ORIGINAL_TARGETS)
