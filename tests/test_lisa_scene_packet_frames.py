"""Native scene packet frames require whole bodies and metadata-only binding."""
from pathlib import Path
import struct
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import lisa_scene_packet_frames as frame
from matching_core import Coff
from windows_debug import FPO, debug_overlay
from windows_tracking import load_target


def fixture(records=None, flags=0x42101048, kind=7):
    """Code-free compiler debug contributions for the undefined owners."""
    records = records or {}
    count = len(frame.REGIONS)
    cursor = 20 + count * 40
    headers, payloads, symbols, strings = [], [], [], bytearray()
    for index, (name, (_, size, _)) in enumerate(frame.REGIONS.items()):
        headers.append(b'.debug$F' + struct.pack('<IIIIIIHHI', 0, 0, 16,
                                               cursor, cursor + 16, 0, 1, 0, flags))
        payloads.append(FPO.pack(*records.get(name, (0, size, 0, frame.ARGUMENTS.get(name, 0), 0)))
                        + struct.pack('<IIH', 0, index, kind))
        symbols.append(struct.pack('<IIIhHBB', 0, 4 + len(strings), 0, 0, 0x20, 2, 0))
        strings.extend(name.encode() + b'\0')
        cursor += 26
    return (struct.pack('<HHIIIHH', 0x14c, count, 0, cursor, count, 0, 0)
            + b''.join(headers + payloads + symbols)
            + struct.pack('<I', 4 + len(strings)) + strings)


class ScenePacketFrameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original)
        cls.addresses = {'_g_lisaScenePolygon': 0x50dddc, '_g_lisaSceneVertices': 0x50dd8c,
                         '_g_lisaDefaultCachedVertices': 0x4cdc1c,
                         '_g_lisaMipBatchCachedVertices': 0x4cdd0c,
                         '_g_lisaScenePolygonsRemaining': 0x50dd6c}
        cls.codes = {name: cls.image.get_data(rva, size)
                     for name, (rva, size, _) in frame.REGIONS.items()}
        cls.rows = list(FPO.iter_unpack(debug_overlay(cls.original)[2]))

    def derive(self, name, code=None, polygon=0x50dddc, vertices=0x50dd8c,
               cached_vertices=None, remaining=0x50dd6c):
        return frame.original_frame(name, self.codes[name] if code is None else code,
                                    0x400000 + frame.REGIONS[name][0], polygon, vertices,
                                    cached_vertices=(self.addresses.get(frame.CACHED.get(name))
                                                     if cached_vertices is None else cached_vertices),
                                    remaining=remaining)

    def frames(self):
        return {name: self.derive(name) for name in frame.REGIONS}

    def object(self, codes=None):
        bodies = self.codes if codes is None else codes
        return SimpleNamespace(data=b'complete-owner-fixture', function=lambda name: (bodies[name], []))

    def test_billboard_and_existing_scene_frames_agree_with_native_rows(self):
        self.assertEqual(len(frame.REGIONS), 13)
        for name, (rva, size, _) in frame.REGIONS.items():
            derived = self.derive(name)
            with self.subTest(symbol=name):
                self.assertIn((rva, *derived[1:]), self.rows)
                if name in frame.BILLBOARDS:
                    self.assertEqual(derived, (0, size, 1, 0, 13 | (4 << 8) | (1 << 12)))
                elif name == frame.SHADOW:
                    self.assertEqual(derived, (0, 492, 3, 0, 0x1412))
                elif name in frame.INDEXED:
                    self.assertEqual(derived, (0, size, 5, 0, 0x1407))
                elif name in frame.EXTENDED_FRAMES:
                    locals_count, prologue = frame.EXTENDED_FRAMES[name]
                    self.assertEqual(derived, (0, size, locals_count,
                                               frame.ARGUMENTS.get(name, 0), 0x1400 | prologue))
                else:
                    self.assertEqual(derived[2], 0)

    def test_billboard_prologue_epilogue_extent_and_extra_return_fail(self):
        for name in frame.BILLBOARDS:
            for offset in [2, 3, 4, 5, 8, 12, 15, -17, -14, -13, -12, -6, -5, -4, -1]:
                raw = bytearray(self.codes[name]); raw[offset] ^= 1
                with self.subTest(symbol=name, offset=offset), self.assertRaises(ValueError):
                    self.derive(name, bytes(raw))
            with self.assertRaises(ValueError):
                self.derive(name, self.codes[name][:-1])
            raw = bytearray(self.codes[name]); raw[0x29] = 0xc3
            with self.assertRaises(ValueError):
                self.derive(name, bytes(raw))

    def test_billboard_canonical_polygon_and_vertices_are_required(self):
        for name in frame.BILLBOARDS:
            with self.subTest(symbol=name), self.assertRaises(ValueError):
                self.derive(name, polygon=0x50dde0)
            with self.subTest(symbol=name), self.assertRaises(ValueError):
                self.derive(name, vertices=0x50dd90)

    def test_shadow_native_entry_and_both_polygon_consuming_exits_are_required(self):
        name = frame.SHADOW
        self.assertEqual(self.derive(name), (0, 492, 3, 0, 0x1412))
        # Three local words, four saves, original interleaved restores and20-byte stride.
        for offset in [2, 4, 8, 9, 12, 13, 14, 15, 19, 23,
                       0x1c2, 0x1c7, 0x1ca, 0x1cb, 0x1cc, 0x1ce, 0x1d2, 0x1d5, 0x1d6,
                       0x1d7, 0x1dc, 0x1df, 0x1e0, 0x1e1, 0x1e3, 0x1e7, 0x1ea, 0x1eb]:
            raw = bytearray(self.codes[name]); raw[offset] ^= 1
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                self.derive(name, bytes(raw))
        for polygon, vertices in [(0x50dde0, 0x50dd8c), (0x50dddc, 0x50dd90)]:
            with self.assertRaises(ValueError):
                self.derive(name, polygon=polygon, vertices=vertices)

    def test_shadow_truncated_extra_return_and_duplicate_exit_fail(self):
        name = frame.SHADOW
        for code in [self.codes[name][:-1], self.codes[name] + b'\x90']:
            with self.assertRaises(ValueError):
                self.derive(name, code)
        raw = bytearray(self.codes[name]); raw[0x29] = 0xc3
        with self.assertRaises(ValueError):
            self.derive(name, bytes(raw))
        raw = bytearray(self.codes[name]); raw[0x1d6] = 0x90
        with self.assertRaises(ValueError):
            self.derive(name, bytes(raw))

    def test_indexed_entries_and_both_five_word_restore_exits_are_required(self):
        for name in frame.INDEXED:
            size = frame.REGIONS[name][1]
            self.assertEqual(self.derive(name), (0, size, 5, 0, 0x1407))
            for offset in [2, 3, 4, 5, 6, 9, 13, 16, 20, 24,
                           *range(size - 42, size)]:
                raw = bytearray(self.codes[name]); raw[offset] ^= 1
                with self.subTest(symbol=name, offset=offset), self.assertRaises(ValueError):
                    self.derive(name, bytes(raw))
            for polygon, vertices in [(0x50dde0, 0x50dd8c), (0x50dddc, 0x50dd90)]:
                with self.assertRaises(ValueError):
                    self.derive(name, polygon=polygon, vertices=vertices)

    def test_indexed_truncated_extra_and_missing_returns_fail(self):
        for name in frame.INDEXED:
            for code in [self.codes[name][:-1], self.codes[name] + b'\x90']:
                with self.subTest(symbol=name), self.assertRaises(ValueError):
                    self.derive(name, code)
            for offset in [7, len(self.codes[name]) - 22]:
                raw = bytearray(self.codes[name]); raw[offset] = 0xc3 if offset == 7 else 0x90
                with self.subTest(symbol=name, offset=offset), self.assertRaises(ValueError):
                    self.derive(name, bytes(raw))

    def test_batch_and_blend_entries_and_both_native_epilogues_are_required(self):
        for name, (_, prologue) in frame.EXTENDED_FRAMES.items():
            size = frame.REGIONS[name][1]
            tail = 19 if name in frame.BATCHES else 17
            for offset in [*range(prologue), *range(size - tail * 2, size)]:
                raw = bytearray(self.codes[name]); raw[offset] ^= 1
                with self.subTest(symbol=name, offset=offset), self.assertRaises(ValueError):
                    self.derive(name, bytes(raw))
            with self.assertRaises(ValueError):
                self.derive(name, polygon=0x50dde0)
            if name in frame.BATCHES:
                with self.assertRaises(ValueError):
                    self.derive(name, vertices=0x50dd90)

    def test_batch_cache_and_compensating_counter_are_canonical(self):
        for name in frame.BATCHES:
            with self.assertRaises(ValueError):
                self.derive(name, cached_vertices=self.addresses[frame.CACHED[name]] + 4)
            with self.assertRaises(ValueError):
                self.derive(name, remaining=0x50dd70)
            with self.assertRaisesRegex(ValueError, 'cache and remaining-count'):
                frame.original_frame(name, self.codes[name], 0x400000 + frame.REGIONS[name][0],
                                     0x50dddc, 0x50dd8c)

    def test_batch_blend_extents_returns_and_argument_placeholders_are_required(self):
        correct = self.frames()
        for name, (_, prologue) in frame.EXTENDED_FRAMES.items():
            tail = 19 if name in frame.BATCHES else 17
            for code in [self.codes[name][:-1], self.codes[name] + b'\x90']:
                with self.subTest(symbol=name), self.assertRaises(ValueError):
                    self.derive(name, code)
            for offset in [prologue, len(self.codes[name]) - tail - 1]:
                raw = bytearray(self.codes[name]); raw[offset] = 0xc3 if offset == prologue else 0x90
                with self.subTest(symbol=name, offset=offset), self.assertRaises(ValueError):
                    self.derive(name, bytes(raw))
            partial = dict(correct); partial.pop(name)
            with self.assertRaisesRegex(ValueError, 'every complete body'):
                frame.bind_frames(fixture(), partial)
        self.assertEqual(correct[frame.BLEND][3], 2)
        with self.assertRaises(ValueError):
            frame.bind_frames(fixture({frame.BLEND: (0, 989, 0, 0, 0)}), correct)

    def test_binding_changes_only_debug_fields_and_keeps_all_symbolic_owners(self):
        raw = fixture(); derived = self.frames(); bound = frame.bind_frames(raw, derived)
        before, after = Coff(raw), Coff(bound)
        self.assertEqual(len(raw), len(bound))
        self.assertEqual(before.symbols, after.symbols)
        allowed = set()
        for index, name in enumerate(frame.REGIONS):
            old, new = before.sections[index], after.sections[index]
            self.assertEqual(old['relocations'], new['relocations'])
            self.assertEqual(old['flags'], new['flags'])
            self.assertEqual(FPO.unpack(new['data']), derived[name])
            offset, = struct.unpack('<I', raw[20 + index * 40 + 20:20 + index * 40 + 24])
            allowed.update(offset + field for field in [8, 9, 10, 11, 14, 15])
        changed = {i for i, (a, b) in enumerate(zip(raw, bound)) if a != b}
        self.assertTrue(changed)
        self.assertTrue(changed <= allowed)

    def test_partial_extra_and_unqualified_frame_sets_fail(self):
        correct = self.frames()
        partial = dict(correct); partial.pop(next(iter(frame.BILLBOARDS)))
        extra = dict(correct, foreign=(0, 1, 0, 0, 0))
        for frames in [partial, extra]:
            with self.assertRaisesRegex(ValueError, 'every complete body'):
                frame.bind_frames(fixture(), frames)
        for name in frame.BILLBOARDS | frame.INDEXED | set(frame.EXTENDED_FRAMES) | {frame.SHADOW}:
            for field in range(5):
                frames = dict(correct); changed = list(frames[name]); changed[field] ^= 1
                frames[name] = tuple(changed)
                with self.subTest(symbol=name, field=field), self.assertRaisesRegex(ValueError, 'native layout'):
                    frame.bind_frames(fixture(), frames)

    def test_changed_or_already_bound_compiler_debug_records_fail(self):
        correct = self.frames()
        for name in frame.BILLBOARDS | frame.INDEXED | set(frame.EXTENDED_FRAMES) | {frame.SHADOW}:
            for record in [(0, frame.REGIONS[name][1] - 1, 0, 0, 0),
                           (0, frame.REGIONS[name][1], 1, 0, 0), correct[name]]:
                with self.subTest(symbol=name, record=record), self.assertRaises(ValueError):
                    frame.bind_frames(fixture({name: record}), correct)
        for raw in [fixture(flags=0x40101040), fixture(kind=6)]:
            with self.assertRaises(ValueError):
                frame.bind_frames(raw, correct)

    def test_object_gate_requires_all_thirteen_complete_matching_bodies(self):
        with patch.object(frame, 'bind_frames', return_value=b'bound') as bind:
            self.assertEqual(frame.verify_object(self.object(), self.original, self.addresses), self.frames())
            bind.assert_called_once_with(b'complete-owner-fixture', self.frames())
        for name in frame.REGIONS:
            for mutation in ['truncate', 'middle']:
                codes = dict(self.codes)
                if mutation == 'truncate':
                    codes[name] = codes[name][:-1]
                else:
                    raw = bytearray(codes[name]); raw[0x30] ^= 1; codes[name] = bytes(raw)
                with self.subTest(symbol=name, mutation=mutation), self.assertRaisesRegex(ValueError, 'complete matching'):
                    frame.verify_object(self.object(codes), self.original, self.addresses)

    def test_original_frame_fields_must_follow_instruction_evidence(self):
        entry = next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type == 3)
        for name in frame.BILLBOARDS | frame.INDEXED | set(frame.EXTENDED_FRAMES) | {frame.SHADOW}:
            rva = frame.REGIONS[name][0]
            index = next(i for i, row in enumerate(self.rows) if row[0] == rva)
            for field in [4, 8, 12, 14]:
                raw = bytearray(self.original)
                raw[entry.PointerToRawData + index * 16 + field] ^= 1
                with self.subTest(symbol=name, field=field), self.assertRaisesRegex(ValueError, 'FPO fields'):
                    frame.verify_object(self.object(), bytes(raw), self.addresses)
