"""The mesh replacement's debug frame requires the complete native producer."""
from pathlib import Path
import struct
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import race_mesh_reset_frame as frame
from matching_core import Coff
from windows_debug import FPO, debug_overlay
from windows_tracking import load_target


def fixture(record=(0, frame.SIZE, 0, 1, 0), flags=0x42101048, kind=7):
    name = frame.SYMBOL.encode() + b'\0'
    return (struct.pack('<HHIIIHH', 0x14c, 1, 0, 86, 1, 0, 0)
            + b'.debug$F' + struct.pack('<IIIIIIHHI', 0, 0, 16, 60, 76, 0, 1, 0, flags)
            + FPO.pack(*record) + struct.pack('<IIH', 0, 0, kind)
            + struct.pack('<IIIhHBB', 0, 4, 0, 0, 0x20, 2, 0)
            + struct.pack('<I', 4 + len(name)) + name)


class RaceMeshResetFrameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original)
        cls.code = cls.image.get_data(frame.RVA, frame.SIZE)
        cls.addresses = {'_g_pGamePlayers': 0x552ffc}

    def test_native_frame_has_one_local_one_argument_four_saves_and_the_original_nop(self):
        self.assertEqual(frame.original_frame(self.code, 0x4269a0, 0x552ffc), (0, 403, 1, 1, 5144))
        self.assertIn((frame.RVA, *frame.FRAME[1:]), list(FPO.iter_unpack(debug_overlay(self.original)[2])))

    def test_changed_prologue_saves_return_extent_or_players_operand_fail(self):
        for offset in [0, 4, 7, 11, 18, 22, 23, 395, 396, 397, 398, 399, 402]:
            changed = bytearray(self.code); changed[offset] ^= 1
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                frame.original_frame(bytes(changed), 0x4269a0, 0x552ffc)
        with self.assertRaises(ValueError): frame.original_frame(self.code[:-1], 0x4269a0, 0x552ffc)
        with self.assertRaises(ValueError): frame.original_frame(self.code, 0x4269a0, 0x552ff8)

    def test_binding_changes_only_three_debug_bytes_and_keeps_the_real_argument_count(self):
        raw = fixture(); bound = frame.bind_frame(raw, frame.FRAME)
        before, after = Coff(raw), Coff(bound)
        self.assertEqual(len(raw), len(bound)); self.assertEqual(before.symbols, after.symbols)
        self.assertEqual(before.sections[0]['relocations'], after.sections[0]['relocations'])
        self.assertEqual(before.sections[0]['flags'], after.sections[0]['flags'])
        self.assertEqual(FPO.unpack(after.sections[0]['data']), frame.FRAME)
        self.assertEqual({i for i, (a, b) in enumerate(zip(raw, bound)) if a != b}, {68, 74, 75})

    def test_altered_placeholders_wrong_frames_and_foreign_metadata_fail(self):
        for record in [(0, 402, 0, 1, 0), (0, 403, 1, 1, 0), (0, 403, 0, 0, 0), frame.FRAME]:
            with self.subTest(record=record), self.assertRaises(ValueError): frame.bind_frame(fixture(record), frame.FRAME)
        for raw in [fixture(flags=0x40101040), fixture(kind=6)]:
            with self.assertRaises(ValueError): frame.bind_frame(raw, frame.FRAME)
        for field in range(5):
            changed = list(frame.FRAME); changed[field] ^= 1
            with self.subTest(field=field), self.assertRaises(ValueError): frame.bind_frame(fixture(), changed)

    def test_complete_function_comparison_precedes_metadata_binding(self):
        good = SimpleNamespace(data=b'fixture', function=lambda name: (self.code, []))
        with patch.object(frame, 'bind_frame', return_value=b'bound') as bind:
            self.assertEqual(frame.verify_object(good, self.original, self.addresses), frame.FRAME)
            bind.assert_called_once_with(b'fixture', frame.FRAME)
        for code in [self.code[:-1], self.code[:0x65] + b'\x90' + self.code[0x66:]]:
            changed = SimpleNamespace(data=b'fixture', function=lambda name: (code, []))
            with self.assertRaisesRegex(ValueError, 'complete matching'):
                frame.verify_object(changed, self.original, self.addresses)

    def test_native_fpo_cannot_substitute_for_the_instruction_proof(self):
        entry = next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type == 3)
        rows = list(FPO.iter_unpack(debug_overlay(self.original)[2]))
        index = next(i for i, row in enumerate(rows) if row[0] == frame.RVA)
        good = SimpleNamespace(data=b'fixture', function=lambda name: (self.code, []))
        for field in [4, 8, 12, 14]:
            raw = bytearray(self.original); raw[entry.PointerToRawData + index * 16 + field] ^= 1
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, 'FPO fields'):
                frame.verify_object(good, bytes(raw), self.addresses)


if __name__ == '__main__': unittest.main()
