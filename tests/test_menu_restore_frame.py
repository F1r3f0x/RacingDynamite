"""Menu FPO guards; synthetic COFF fixtures contain debug metadata only."""
import json
from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import menu_background_frames as debug
from matching_build import ROOT
from matching_core import Coff
from windows_debug import FPO, compiler_frame_offset, debug_overlay
from windows_tracking import load_target


def fixture(entries=None, *, flags=0x42101048, kind=7, alias_data=False):
    entries = list(debug.REGIONS.items()) if entries is None else entries
    count = len(entries) + int(alias_data)
    start = 20 + 40 * count
    strings, headers, payloads, symbols = bytearray(4), [], [], []
    for index, (name, (_, size, _, arguments)) in enumerate(entries):
        offset = len(strings)
        strings.extend(name.encode() + b'\0')
        headers.append(b'.debug$F' + struct.pack('<IIIIIIHHI', 0, 0, FPO.size,
                       start + 26 * index, start + 26 * index + FPO.size,
                       0, 1, 0, flags))
        payloads.append(FPO.pack(0, size, 0, arguments, 0) + struct.pack('<IIH', 0, index, kind))
        symbols.append(struct.pack('<IIIhHBB', 0, offset, 0, 0, 0x20, 2, 0))
    if alias_data:
        headers.append(b'.data\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, FPO.size,
                       start, 0, 0, 0, 0, 0xc0000040))
    struct.pack_into('<I', strings, 0, len(strings))
    return (struct.pack('<HHIIIHH', 0x14c, count, 0, start + 26 * len(entries),
                        len(entries), 0, 0) + b''.join(headers + payloads + symbols) + bytes(strings))


class MenuRestoreFrameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original, fast_load=True)
        cls.base = cls.image.OPTIONAL_HEADER.ImageBase
        cls.rva, cls.size, _, _ = debug.REGIONS[debug.RESTORE_SETTINGS]
        cls.code = cls.image.get_data(cls.rva, cls.size)
        addresses = {name: entry['va'] for name, entry in
                     json.loads((ROOT / 'decomp/matching.json').read_text())['global_symbols'].items()}
        cls.frames = {name: debug.original_frame(name, cls.image.get_data(rva, size),
                      cls.base + rva, cls.base + debug.REMAP['_g_menuGlyphRemapUpper'], addresses)
                      for name, (rva, size, _, _) in debug.REGIONS.items()}
        cls.overlay = debug_overlay(cls.original)
        cls.rows = list(FPO.iter_unpack(cls.overlay[2]))
        cls.symbols = {debug.RESTORE_SETTINGS: dict(address=cls.base + cls.rva,
                                                  function=True, owner='menu.obj')}

    def test_original_prologue_saved_registers_and_frame_agree(self):
        self.assertEqual(self.frames[debug.RESTORE_SETTINGS], (0, 65, 0, 2, 0x309))
        overlapping = [r for r in self.rows if r[0] < self.rva + self.size and r[0] + r[1] > self.rva]
        self.assertEqual(overlapping, [(self.rva, 65, 0, 2, 0x309)])
        result = debug.verify_linked_restore_frame(self.original, self.original, self.symbols)
        self.assertEqual(result['linked_fpo'], list(overlapping[0]))
        self.assertEqual(result['native_bytes'], 65)

    def test_prologue_epilogue_and_complete_extent_are_required(self):
        trials = [self.code[:-1], self.code + b'\0']
        for offset in [0, 4, 8, 0x3d, 0x3f, 0x40]:
            code = bytearray(self.code)
            code[offset] = 0x90  # Deliberately invalid reference input, never emitted as game code.
            trials.append(bytes(code))
        for code in trials:
            with self.subTest(size=len(code)), self.assertRaisesRegex(ValueError, 'frame instructions differ'):
                debug.original_frame(debug.RESTORE_SETTINGS, code, self.base + self.rva, None, {})

    def test_binding_changes_only_owned_fpo_payloads(self):
        raw = fixture()
        before = Coff(raw)
        changed = debug.bind_frames(raw, self.frames)
        after = Coff(changed)
        self.assertEqual(len(raw), len(changed))
        self.assertEqual(before.symbols, after.symbols)
        allowed = set()
        for index, (name, (_, size, _, arguments)) in enumerate(debug.REGIONS.items()):
            offset = compiler_frame_offset(raw, name, (0, size, 0, arguments, 0))
            allowed.update(range(offset, offset + FPO.size))
            self.assertEqual(after.sections[index], {**before.sections[index],
                             'data': FPO.pack(*self.frames[name])})
        self.assertLessEqual({i for i, (a, b) in enumerate(zip(raw, changed)) if a != b}, allowed)
        offset = compiler_frame_offset(raw, debug.RESTORE_SETTINGS, (0, 65, 0, 2, 0))
        previous = bytearray(changed)
        FPO.pack_into(previous, offset, 0, 65, 0, 2, 0)
        self.assertEqual({i for i, (a, b) in enumerate(zip(previous, changed)) if a != b},
                         {offset + 14, offset + 15})

    def test_missing_duplicate_altered_or_rebound_placeholders_fail(self):
        entries = list(debug.REGIONS.items())
        cases = [fixture(entries[:-1]), fixture(entries + entries[:1]),
                 fixture(flags=0x42101848), fixture(kind=6)]
        raw = bytearray(fixture())
        offset = compiler_frame_offset(raw, debug.RESTORE_SETTINGS, (0, 65, 0, 2, 0))
        struct.pack_into('<H', raw, offset + 12, 1)
        cases.append(bytes(raw))
        cases.append(debug.bind_frames(fixture(), self.frames))
        for raw in cases:
            with self.subTest(size=len(raw)), self.assertRaises(ValueError):
                debug.bind_frames(raw, self.frames)
        incomplete = dict(self.frames)
        incomplete.pop(debug.RESTORE_SETTINGS)
        with self.assertRaisesRegex(ValueError, 'all complete bodies'):
            debug.bind_frames(fixture(), incomplete)
        altered = dict(self.frames)
        altered[debug.RESTORE_SETTINGS] = (0, 65, 1, 2, 0x309)
        with self.assertRaisesRegex(ValueError, 'extent or stack'):
            debug.bind_frames(fixture(), altered)

    def test_metadata_cannot_alias_and_modify_runtime_storage(self):
        raw = fixture(alias_data=True)
        with self.assertRaisesRegex(ValueError, 'foreign section'):
            debug.bind_frames(raw, self.frames)

    def test_linked_owner_function_and_placement_are_required(self):
        for field, value in [('owner', 'foreign.obj'), ('function', False),
                             ('address', self.base + self.rva + 1)]:
            symbols = {debug.RESTORE_SETTINGS: {**self.symbols[debug.RESTORE_SETTINGS], field: value}}
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, 'owner or placement'):
                debug.verify_linked_restore_frame(self.original, self.original, symbols)
        with self.assertRaisesRegex(ValueError, 'owner or placement'):
            debug.verify_linked_restore_frame(self.original, self.original, {})

    def test_original_and_linked_records_require_unique_exact_overlap(self):
        native = (self.rva, 65, 0, 2, 0x309)
        faults = [[r for r in self.rows if r != native], self.rows + [native],
                  self.rows + [(self.rva - 1, 2, 0, 0, 0)]]
        for index in range(5):
            altered = list(native)
            altered[index] += 1
            faults.append([tuple(altered) if r == native else r for r in self.rows])
        for rows in faults:
            bad = (*self.overlay[:2], b''.join(FPO.pack(*r) for r in rows))
            for label, overlays in [('Original', [bad]), ('Linked', [self.overlay, bad])]:
                with self.subTest(label=label, records=len(rows)), patch.object(
                        debug, 'debug_overlay', side_effect=overlays), self.assertRaisesRegex(
                        ValueError, label + ' menu restore FPO presence or fields'):
                    debug.verify_linked_restore_frame(self.original, self.original, self.symbols)


if __name__ == '__main__':
    unittest.main()
