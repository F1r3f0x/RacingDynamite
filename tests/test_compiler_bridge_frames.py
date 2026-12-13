"""Natural bridge frames; COFF fixtures contain debug metadata only.

Native instruction reads are verification oracles, never emitted game bodies or
source-match receipts. Full production source/linked code checks remain required.
"""
from copy import deepcopy
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from matching_core import Coff
from test_lisa_initializer_debug import fpo_fixture
from windows_debug import (FPO, bind_compiler_frame, debug_overlay,
                           verify_compiler_fpo_frame, verify_linked_fpo_frame)
from windows_tracking import load_target


class CompilerBridgeFrameTests(unittest.TestCase):
    cases = (('_Menu_InitRasterizer', 0x2be0, 'menu.obj'),
             ('_Lisa_InitRasterizerBridge', 0x3e6a0, 'lisa3d.obj'))
    frame = (0, 27, 0, 3, 0x202)

    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original, fast_load=True)
        cls.overlay = debug_overlay(cls.original)
        cls.rows = list(FPO.iter_unpack(cls.overlay[2]))

    def fixture(self, name, rva, frame=None, *, entries=None, flags=0x42101048, kind=7):
        raw = fpo_fixture(entries=[(name, (rva, 27))] if entries is None else entries,
                          flags=flags, kind=kind)
        if frame is not None:
            raw = bind_compiler_frame(raw, name, (0, 27, 0, 3, 0), frame)
        coff = Coff(raw)
        # This models a previously qualified body; no code section is produced.
        coff.function = lambda symbol: (self.image.get_data(rva, 27), [])
        return coff

    def test_natural_compiler_frames_agree_with_both_native_entries(self):
        for name, rva, owner in self.cases:
            with self.subTest(symbol=name):
                proof = verify_compiler_fpo_frame(self.fixture(name, rva, self.frame),
                    self.original, name, rva, self.frame, {})
                self.assertEqual(proof['compiler_frame'], list(self.frame))
                symbols = {name: dict(address=0x400000 + rva, function=True, owner=owner)}
                linked = verify_linked_fpo_frame(self.original, self.original,
                    symbols, name, rva, self.frame, owner)
                self.assertEqual(linked['linked_fpo'], [rva, *self.frame[1:]])

    def test_old_naked_placeholder_and_other_source_frame_fields_fail(self):
        for name, rva, _ in self.cases:
            frames = [(0, 27, 0, 3, 0)]
            for field in range(1, 5):
                changed = list(self.frame)
                changed[field] += 1
                frames.append(tuple(changed))
            for frame in frames:
                with self.subTest(symbol=name, frame=frame), self.assertRaises(ValueError):
                    verify_compiler_fpo_frame(self.fixture(name, rva, frame),
                        self.original, name, rva, self.frame, {})

    def test_complete_matching_body_is_a_frame_prerequisite(self):
        for name, rva, _ in self.cases:
            code = self.image.get_data(rva, 27)
            for body in (code[:-1], code + b'\0', bytes([code[0] ^ 1]) + code[1:]):
                coff = self.fixture(name, rva, self.frame)
                coff.function = lambda symbol: (body, [])
                with self.subTest(symbol=name, size=len(body)), self.assertRaisesRegex(
                        ValueError, 'complete matching body'):
                    verify_compiler_fpo_frame(coff, self.original, name, rva, self.frame, {})

    def test_missing_duplicate_removed_or_rebound_source_rows_fail(self):
        for name, rva, _ in self.cases:
            fixtures = [self.fixture(name, rva, entries=[]),
                        self.fixture(name, rva, entries=[(name, (rva, 27))] * 2),
                        self.fixture(name, rva, flags=0x42101848),
                        self.fixture(name, rva, kind=6)]
            for coff in fixtures:
                with self.subTest(symbol=name), self.assertRaises(ValueError):
                    verify_compiler_fpo_frame(coff, self.original, name, rva, self.frame, {})

    def test_original_and_linked_require_unique_exact_overlapping_rows(self):
        name, rva, owner = self.cases[0]
        native = (rva, *self.frame[1:])
        faults = [[row for row in self.rows if row != native], self.rows + [native],
                  self.rows + [(rva - 1, 2, 0, 0, 0)]]
        for field in range(1, 5):
            altered = list(native)
            altered[field] += 1
            faults.append([tuple(altered) if row == native else row for row in self.rows])
        symbols = {name: dict(address=0x400000 + rva, function=True, owner=owner)}
        for rows in faults:
            bad = (*self.overlay[:2], b''.join(FPO.pack(*row) for row in rows))
            for label, overlays in [('Original', [bad]), ('Linked', [self.overlay, bad])]:
                with self.subTest(label=label), patch('windows_debug.debug_overlay',
                        side_effect=overlays), self.assertRaisesRegex(
                        ValueError, label + ' compiler FPO presence or fields'):
                    verify_linked_fpo_frame(self.original, self.original,
                        symbols, name, rva, self.frame, owner)

    def test_linked_frames_require_the_real_function_owner_and_extent(self):
        for name, rva, owner in self.cases:
            symbols = {name: dict(address=0x400000 + rva, function=True, owner=owner)}
            for fault in ('missing', 'owner', 'function', 'address'):
                changed = deepcopy(symbols)
                if fault == 'missing':
                    del changed[name]
                elif fault == 'owner':
                    changed[name]['owner'] = 'foreign.obj'
                elif fault == 'function':
                    changed[name]['function'] = False
                else:
                    changed[name]['address'] = 0
                with self.subTest(symbol=name, fault=fault), self.assertRaises(ValueError):
                    verify_linked_fpo_frame(self.original, self.original,
                        changed, name, rva, self.frame, owner)

    def test_frame_input_cannot_replace_a_native_extent_with_a_prefix(self):
        name, rva, _ = self.cases[0]
        coff = self.fixture(name, rva, self.frame)
        for frame in ((0, 26, 0, 3, 0x202), (1, 27, 0, 3, 0x202),
                      (0, 0, 0, 3, 0x202), (False, 27, 0, 3, 0x202)):
            with self.subTest(frame=frame), self.assertRaises(ValueError):
                verify_compiler_fpo_frame(coff, self.original, name, rva, frame, {})
