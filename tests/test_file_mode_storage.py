import struct
import unittest
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))

import pefile
from file_mode_storage import FIELDS, READERS, START, verify_linked
from windows_tracking import load_target


class FileModeStorageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.pe = pefile.PE(data=cls.original)
        cls.symbols = {name: dict(address=START + delta, owner='file_sound_storage.obj', function=False)
                       for name, delta in FIELDS.items()}
        cls.symbols.update({name: dict(address=0x400000 + rva, owner='file.obj', function=True)
                            for name, (rva, _, _) in READERS.items()})

    def test_original_version_and_file_modes(self):
        result = verify_linked(self.original, self.original, self.symbols)
        self.assertEqual((result['initialized_bytes'], result['references']), (20, 3))

    def test_preserve_unused_version_and_alignment(self):
        for delta in (0, 10, 14, 15):
            with self.subTest(delta=delta):
                changed = bytearray(self.original)
                changed[self.pe.get_offset_from_rva(START - 0x400000 + delta)] ^= 1
                with self.assertRaisesRegex(ValueError, 'alignment bytes'):
                    verify_linked(self.original, bytes(changed), self.symbols)

    def test_reject_wrong_mode_at_an_existing_push(self):
        changed = bytearray(self.original)
        struct.pack_into('<I', changed, self.pe.get_offset_from_rva(0x5777b), START + 12)
        with self.assertRaisesRegex(ValueError, 'PUSH'):
            verify_linked(self.original, bytes(changed), self.symbols)
