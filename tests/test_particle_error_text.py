from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from race_native_assets import PARTICLE_ERROR_READERS, PARTICLE_ERRORS_VA, verify_particle_error_text
from windows_debug import FPO, debug_overlay
from windows_tracking import load_target


class ParticleErrorTextTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.pe = pefile.PE(data=cls.original)
        cls.symbols = {name: dict(address=0x400000 + rva, owner='race.obj', function=True)
                       for name, (rva, _, _) in PARTICLE_ERROR_READERS.items()}
        cls.symbols['_g_raceParticleErrors'] = dict(address=PARTICLE_ERRORS_VA,
                                                    owner='race.obj', function=False)
        cls.symbols['_Log_Printf'] = dict(address=0x45b5c0, owner='log.obj', function=True)

        sizes = {rva: size for rva, size, *_ in FPO.iter_unpack(debug_overlay(cls.original)[2])}
        cls.functions = [dict(source='decomp/src/race.c', symbol=name, linked_va=0x400000 + rva,
                              complete_bytes=sizes[rva]) for name, (rva, _, _) in PARTICLE_ERROR_READERS.items()]

    def test_original_messages_and_all_failure_calls(self):
        proof = verify_particle_error_text(self.original, self.original, self.symbols, self.functions)
        self.assertEqual((proof['initialized_bytes'], proof['strings'], proof['calls']), (248, 7, 9))

    def test_rejects_changed_storage_target_and_call(self):
        for rva, replacement in ((0x993d7, b'\x01'), (0x2e4fa, struct.pack('<I', 0x4993d8)),
                                 (0x2e9b2 + 5, b'\x01')):
            with self.subTest(rva=rva):
                data = bytearray(self.original)
                offset = self.pe.get_offset_from_rva(rva)
                data[offset:offset + len(replacement)] = replacement
                with self.assertRaises(ValueError):
                    verify_particle_error_text(self.original, bytes(data), self.symbols, self.functions)
