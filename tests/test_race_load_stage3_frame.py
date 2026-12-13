"""Require complete native Stage 3 code, frame and writable format ownership."""
from copy import deepcopy
from pathlib import Path
import struct
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import race_load_stage3_frame as frame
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


def format_fixture():
    return SimpleNamespace(symbols={0: dict(name=frame.FORMAT_SYMBOL, section=1, value=4, storage=2, type=0)},
        sections=[dict(flags=0xc0400040, size=20, data=b'head' + frame.FORMAT, relocations=[])])


class RaceStage3FrameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original)
        cls.code = cls.image.get_data(frame.RVA, frame.SIZE)
        cls.addresses = {frame.FORMAT_SYMBOL: 0x400000 + frame.FORMAT_RVA}

    def test_native_cdecl_frame_uses_the_52_byte_path_and_saved_edi(self):
        self.assertEqual(frame.original_frame(self.code, 0x418c40), (0, 386, 13, 0, 260))
        self.assertIn((frame.RVA, *frame.FRAME[1:]), list(FPO.iter_unpack(debug_overlay(self.original)[2])))

    def test_truncated_frames_changed_saves_and_extra_stack_activity_fail(self):
        for offset in [2, 3, 0x17d, 0x180, 0x181]:
            changed = bytearray(self.code); changed[offset] ^= 1
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                frame.original_frame(bytes(changed), 0x418c40)
        with self.assertRaises(ValueError): frame.original_frame(self.code[:-1], 0x418c40)
        changed = bytearray(self.code); changed[4] = 0xc3
        with self.assertRaises(ValueError): frame.original_frame(bytes(changed), 0x418c40)

    def test_frame_binding_changes_only_three_debug_payload_bytes(self):
        raw = fixture(); bound = frame.bind_frame(raw, frame.FRAME)
        before, after = Coff(raw), Coff(bound)
        self.assertEqual(len(raw), len(bound)); self.assertEqual(before.symbols, after.symbols)
        self.assertEqual(before.sections[0]['relocations'], after.sections[0]['relocations'])
        self.assertEqual(before.sections[0]['flags'], after.sections[0]['flags'])
        self.assertEqual(FPO.unpack(after.sections[0]['data']), frame.FRAME)
        self.assertEqual({i for i, (a, b) in enumerate(zip(raw, bound)) if a != b}, {68, 74, 75})

    def test_unknown_frames_and_altered_compiler_placeholders_fail(self):
        for record in [(0, 385, 0, 0, 0), (0, 386, 1, 0, 0), (0, 386, 0, 1, 0), frame.FRAME]:
            with self.subTest(record=record), self.assertRaises(ValueError): frame.bind_frame(fixture(record), frame.FRAME)
        for raw in [fixture(flags=0x40101040), fixture(kind=6)]:
            with self.assertRaises(ValueError): frame.bind_frame(raw, frame.FRAME)
        for field in range(5):
            changed = list(frame.FRAME); changed[field] ^= 1
            with self.subTest(field=field), self.assertRaises(ValueError): frame.bind_frame(fixture(), changed)

    def test_object_gate_requires_the_entire_body_before_binding(self):
        coff = SimpleNamespace(data=b'fixture', function=lambda name: (self.code, []))
        with patch.object(frame, 'bind_frame', return_value=b'bound') as bind:
            self.assertEqual(frame.verify_object(coff, self.original, {}), frame.FRAME)
            bind.assert_called_once_with(b'fixture', frame.FRAME)
        for code in [self.code[:-1], self.code[:0x65] + b'\x90' + self.code[0x66:]]:
            altered = SimpleNamespace(data=b'fixture', function=lambda name: (code, []))
            with self.assertRaisesRegex(ValueError, 'complete matching'):
                frame.verify_object(altered, self.original, {})

    def test_native_fpo_records_cannot_substitute_for_instruction_proof(self):
        entry = next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type == 3)
        rows = list(FPO.iter_unpack(debug_overlay(self.original)[2]))
        index = next(i for i, row in enumerate(rows) if row[0] == frame.RVA)
        coff = SimpleNamespace(data=b'fixture', function=lambda name: (self.code, []))
        for field in [4, 8, 12, 14]:
            raw = bytearray(self.original); raw[entry.PointerToRawData + index * 16 + field] ^= 1
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, 'FPO fields'):
                frame.verify_object(coff, bytes(raw), {})

    def test_format_owner_retains_writable_exact_non_pointer_backing(self):
        good = format_fixture()
        proof = frame.verify_format_owner(good, self.original, self.addresses)
        self.assertEqual((proof['initialized_bytes'], proof['writable'], proof['new_storage']), (16, True, False))
        for fault in ['readonly', 'code', 'uninitialized', 'bytes', 'relocation', 'missing', 'duplicate', 'visibility', 'type', 'extent']:
            bad = deepcopy(good)
            if fault == 'readonly': bad.sections[0]['flags'] = 0x40400040
            elif fault == 'code': bad.sections[0]['flags'] |= 0x20000020
            elif fault == 'uninitialized': bad.sections[0]['flags'] = 0xc0400080
            elif fault == 'bytes': bad.sections[0]['data'] = b'head' + b'X' + frame.FORMAT[1:]
            elif fault == 'relocation': bad.sections[0]['relocations'] = [(1, '_pointer', 6)]
            elif fault == 'missing': bad.symbols = {}
            elif fault == 'duplicate': bad.symbols[1] = dict(bad.symbols[0])
            elif fault == 'visibility': bad.symbols[0]['storage'] = 3
            elif fault == 'type': bad.symbols[0]['type'] = 32
            else: bad.sections[0]['size'] = 19
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                frame.verify_format_owner(bad, self.original, self.addresses)
        with self.assertRaises(ValueError): frame.verify_format_owner(good, self.original, {frame.FORMAT_SYMBOL: 0x498a00})

    def test_format_evidence_rejects_changed_original_permissions_or_bytes(self):
        for fault in ['permission', 'payload']:
            raw = bytearray(self.original)
            if fault == 'permission':
                section = self.image.get_section_by_rva(frame.FORMAT_RVA)
                struct.pack_into('<I', raw, section.get_file_offset() + 36, 0x40000040)
            else: raw[self.image.get_offset_from_rva(frame.FORMAT_RVA) + 15] = 1
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                frame.verify_format_owner(format_fixture(), bytes(raw), self.addresses)

    def test_linked_format_uses_the_existing_owner_and_actual_writable_position(self):
        section = self.image.get_section_by_rva(frame.FORMAT_RVA)
        record = dict(address=0x400000 + frame.FORMAT_RVA, owner='race_scene_init.obj', function=False,
                      segment=self.image.sections.index(section) + 1, offset=frame.FORMAT_RVA - section.VirtualAddress)
        proof = frame.verify_linked_format(self.original, self.original, {frame.FORMAT_SYMBOL: record})
        self.assertEqual(proof['initialized_bytes'], 16)
        for field in ['owner', 'function', 'address', 'segment', 'offset']:
            bad = dict(record)
            if field == 'owner': bad[field] = 'race.obj'
            elif field == 'function': bad[field] = True
            else: bad[field] += 1
            with self.subTest(field=field), self.assertRaises(ValueError):
                frame.verify_linked_format(self.original, self.original, {frame.FORMAT_SYMBOL: bad})
