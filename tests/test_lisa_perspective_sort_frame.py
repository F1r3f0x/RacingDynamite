"""The native sorter frame requires complete code and ordered restores."""
from pathlib import Path
import struct
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import lisa_perspective_sort_frame as frame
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


class PerspectiveSortFrameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original)
        cls.code = cls.image.get_data(frame.RVA, frame.SIZE)
        cls.addresses = {'_g_lisaPerspectiveSortWork': 0x63b580,
                         '_g_lisaPerspectiveCurrentVertex': 0x4b63d0}

    def derive(self, code=None, work=0x63b580, current=0x4b63d0):
        return frame.original_frame(self.code if code is None else code, 0x4512e0, work, current)

    def test_native_frame_includes_the_position_base_adjustment(self):
        self.assertEqual(self.derive(), (0, 388, 2, 1, 14 | (4 << 8) | (1 << 12)))
        self.assertIn((frame.RVA, *frame.FRAME[1:]), list(FPO.iter_unpack(debug_overlay(self.original)[2])))

    def test_frame_operations_restores_extent_and_extra_stack_activity_fail(self):
        for offset in [2, 3, 4, 8, 9, 10, 13, 0x167, 0x168, 0x173, 0x174, 0x17c, 0x183]:
            raw = bytearray(self.code); raw[offset] ^= 1
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                self.derive(bytes(raw))
        with self.assertRaises(ValueError): self.derive(self.code[:-1])
        for opcode in [0xc3, 0x50]:
            raw = bytearray(self.code); raw[0x61] = opcode
            with self.subTest(opcode=opcode), self.assertRaises(ValueError):
                self.derive(bytes(raw))

    def test_canonical_work_and_current_publications_are_required(self):
        with self.assertRaises(ValueError): self.derive(work=0x63b584)
        with self.assertRaises(ValueError): self.derive(current=0x4b63d4)

    def test_binding_preserves_arguments_symbols_and_relocations(self):
        raw = fixture(); bound = frame.bind_frame(raw, self.derive())
        before, after = Coff(raw), Coff(bound)
        self.assertEqual(len(raw), len(bound))
        self.assertEqual(before.symbols, after.symbols)
        self.assertEqual(before.sections[0]['relocations'], after.sections[0]['relocations'])
        self.assertEqual(before.sections[0]['flags'], after.sections[0]['flags'])
        self.assertEqual(FPO.unpack(after.sections[0]['data']), frame.FRAME)
        self.assertEqual(raw[72:74], bound[72:74])
        self.assertEqual({i for i, (a, b) in enumerate(zip(raw, bound)) if a != b}, {68, 74, 75})

    def test_unqualified_or_altered_debug_records_are_rejected(self):
        for record in [(0, 387, 0, 1, 0), (0, 388, 1, 1, 0), (0, 388, 0, 0, 0), frame.FRAME]:
            with self.subTest(record=record), self.assertRaises(ValueError):
                frame.bind_frame(fixture(record), frame.FRAME)
        for raw in [fixture(flags=0x40101040), fixture(kind=6)]:
            with self.assertRaises(ValueError): frame.bind_frame(raw, frame.FRAME)
        for field in range(5):
            value = list(frame.FRAME); value[field] ^= 1
            with self.subTest(field=field), self.assertRaises(ValueError):
                frame.bind_frame(fixture(), value)

    def test_object_gate_checks_the_complete_body_before_binding(self):
        coff = SimpleNamespace(data=b'fixture', function=lambda name: (self.code, []))
        with patch.object(frame, 'bind_frame', return_value=b'bound') as bind:
            self.assertEqual(frame.verify_object(coff, self.original, self.addresses), frame.FRAME)
            bind.assert_called_once_with(b'fixture', frame.FRAME)
        for code in [self.code[:-1], self.code[:0xa6] + b'\x90' + self.code[0xa7:]]:
            coff = SimpleNamespace(data=b'fixture', function=lambda name: (code, []))
            with self.assertRaisesRegex(ValueError, 'complete matching'):
                frame.verify_object(coff, self.original, self.addresses)

    def test_native_fpo_fields_cannot_replace_instruction_evidence(self):
        entry = next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type == 3)
        rows = list(FPO.iter_unpack(debug_overlay(self.original)[2]))
        index = next(i for i, row in enumerate(rows) if row[0] == frame.RVA)
        for field in [4, 8, 12, 14]:
            raw = bytearray(self.original); raw[entry.PointerToRawData + index * 16 + field] ^= 1
            coff = SimpleNamespace(data=b'fixture', function=lambda name: (self.code, []))
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, 'FPO fields'):
                frame.verify_object(coff, bytes(raw), self.addresses)
