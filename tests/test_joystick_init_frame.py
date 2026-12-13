"""The joystick frame requires matching code and changes only its debug record."""
from pathlib import Path
import struct
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import joystick_init_frame as frame
from matching_core import Coff
from windows_debug import FPO, debug_overlay
from windows_tracking import load_target


def fixture(record=(0, frame.SIZE, 0, 0, 0), flags=0x42101048, kind=7):
    name = frame.SYMBOL.encode() + b'\0'
    return (struct.pack('<HHIIIHH', 0x14c, 1, 0, 86, 1, 0, 0)
            + b'.debug$F' + struct.pack('<IIIIIIHHI', 0, 0, 16, 60, 76, 0, 1, 0, flags)
            + FPO.pack(*record) + struct.pack('<IIH', 0, 0, kind)
            + struct.pack('<IIIhHBB', 0, 4, 0, 0, 0x20, 2, 0)
            + struct.pack('<I', 4 + len(name)) + name)


class JoystickFrameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original)
        cls.code = cls.image.get_data(frame.RVA, frame.SIZE)
        cls.addresses = {'_g_joystickPositions': 0x50f740, '_g_joystickDevices': 0x4ba9f0}

    def derive(self, code=None, positions=0x50f740, devices=0x4ba9f0):
        return frame.original_frame(self.code if code is None else code, 0x4596a0, positions, devices)

    def test_native_frame_is_derived_and_agrees_with_original_fpo(self):
        self.assertEqual(self.derive(), (0, 885, 2, 0, 779))
        self.assertIn((frame.RVA, *frame.FRAME[1:]), list(FPO.iter_unpack(debug_overlay(self.original)[2])))

    def test_prologue_epilogue_extent_and_return_changes_fail(self):
        for offset in [2, 8, 9, 10, 0x35f, 0x364, 0x365, 0x36f, 0x370, 0x373, 0x374]:
            code = bytearray(self.code); code[offset] ^= 1
            with self.subTest(offset=offset), self.assertRaises(ValueError): self.derive(bytes(code))
        with self.assertRaises(ValueError): self.derive(self.code[:-1])
        code = bytearray(self.code); code[0x1b] = 0xc3
        with self.assertRaises(ValueError): self.derive(bytes(code))

    def test_storage_addresses_are_part_of_frame_instruction_evidence(self):
        with self.assertRaises(ValueError): self.derive(positions=0x50f744)
        with self.assertRaises(ValueError): self.derive(devices=0x4ba9f4)

    def test_binding_changes_only_local_word_count_and_prologue_register_fields(self):
        raw = fixture(); bound = frame.bind_frame(raw, self.derive())
        self.assertEqual(len(raw), len(bound))
        self.assertEqual(Coff(raw).symbols, Coff(bound).symbols)
        self.assertEqual(Coff(raw).sections[0]['relocations'], Coff(bound).sections[0]['relocations'])
        self.assertEqual(FPO.unpack(Coff(bound).sections[0]['data']), frame.FRAME)
        self.assertTrue({i for i, (a, b) in enumerate(zip(raw, bound)) if a != b} <= {68, 69, 70, 71, 74, 75})

    def test_unqualified_frame_or_altered_compiler_placeholder_is_rejected(self):
        for record in [(0, 884, 0, 0, 0), (0, 885, 1, 0, 0), (0, 885, 0, 1, 0), frame.FRAME]:
            with self.subTest(record=record), self.assertRaises(ValueError): frame.bind_frame(fixture(record), frame.FRAME)
        for raw in [fixture(flags=0x40101040), fixture(kind=6)]:
            with self.assertRaises(ValueError): frame.bind_frame(raw, frame.FRAME)
        with self.assertRaises(ValueError): frame.bind_frame(fixture(), (0, 885, 3, 0, 779))

    def test_object_gate_requires_the_complete_body_before_binding(self):
        coff = SimpleNamespace(data=b'fixture', function=lambda name: (self.code, []))
        with patch.object(frame, 'bind_frame', return_value=b'bound') as bind:
            self.assertEqual(frame.verify_object(coff, self.original, self.addresses), frame.FRAME)
            bind.assert_called_once_with(b'fixture', frame.FRAME)
        for code in [self.code[:-1], self.code[:0x20d] + b'\x90' + self.code[0x20e:]]:
            bad = SimpleNamespace(data=b'fixture', function=lambda name: (code, []))
            with self.assertRaisesRegex(ValueError, 'complete matching'): frame.verify_object(bad, self.original, self.addresses)

    def test_native_fpo_cannot_be_copied_without_instruction_agreement(self):
        entry = next(d.struct for d in self.image.DIRECTORY_ENTRY_DEBUG if d.struct.Type == 3)
        raw = bytearray(self.original)
        rows = list(FPO.iter_unpack(debug_overlay(self.original)[2]))
        index = next(i for i, row in enumerate(rows) if row[0] == frame.RVA)
        struct.pack_into('<I', raw, entry.PointerToRawData + index * 16 + 8, 3)
        coff = SimpleNamespace(data=b'fixture', function=lambda name: (self.code, []))
        with self.assertRaisesRegex(ValueError, 'FPO fields'): frame.verify_object(coff, bytes(raw), self.addresses)
