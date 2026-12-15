from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from cd_command_storage import FIELDS, READERS, START, verify_linked
from windows_tracking import load_target


class CDCommandStorageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.pe = pefile.PE(data=cls.original)
        cls.symbols = {name: dict(address=START + offset, owner='file_sound_storage.obj', function=False)
                       for name, offset in FIELDS.items()}
        cls.symbols.update({name: dict(address=0x400000 + rva, owner='audio.obj', function=True)
                            for name, (rva, _) in READERS.items()})

    def test_original_commands_and_callers(self):
        proof = verify_linked(self.original, self.original, self.symbols)
        self.assertEqual((proof['initialized_bytes'], proof['readers'], proof['references']),
                         (160, 5, 14))

    def test_preserve_zero_cells_and_format_destinations(self):
        for rva, value in ((0xba7df, b'X'), (0x57f86, struct.pack('<I', 0x4ba83a)),
                           (0x57e2e, struct.pack('<I', START + FIELDS['_g_cdTrackPosCommandA']))):
            with self.subTest(rva=rva):
                changed = bytearray(self.original)
                site = self.pe.get_offset_from_rva(rva)
                changed[site:site + len(value)] = value
                with self.assertRaises(ValueError):
                    verify_linked(self.original, bytes(changed), self.symbols)

    def test_distinct_track_query_buffers(self):
        symbols = dict(self.symbols)
        symbols['_g_cdTrackPosCommandB'] = symbols['_g_cdTrackPosCommandA']
        with self.assertRaisesRegex(ValueError, 'order or alignment'):
            verify_linked(self.original, self.original, symbols)
