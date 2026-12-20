"""Confirmation dialog frame and successor placement use complete native evidence."""
from pathlib import Path
import json
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import pefile
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import transition_wave_frames as frames
from windows_debug import FPO, bind_compiler_frame, debug_overlay
from test_lisa_initializer_debug import fpo_fixture
from windows_tracking import load_target

ROOT = Path(__file__).resolve().parents[1]
RVA, SIZE, _ = frames.RACE_REGIONS[frames.CONFIRM]
PROLOGUE = [('sub', 'esp, 4'), ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'),
            ('mov', 'esi, dword ptr [0x563d40]')]
EPILOGUE = [('nop', ''), ('pop', 'edi'), ('pop', 'esi'), ('pop', 'ebx'), ('add', 'esp, 4'), ('ret', '')]


class RaceConfirmDialogFrameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original, fast_load=True)
        cls.code = cls.image.get_data(RVA, SIZE)
        cls.records = list(FPO.iter_unpack(debug_overlay(cls.original)[2]))
        recipe = json.loads((ROOT / 'decomp/code_order.json').read_text())
        cls.symbols = {r['symbol']: dict(address=0x400000 + r['rva'], function=True) for r in recipe['regions']}

    def verify(self, code=None, records=None, prologue=None, locals_count=1, saved=('ebx', 'esi', 'edi')):
        coff = SimpleNamespace(function=lambda name: (self.code if code is None else code, []))
        return frames.verify_frame(coff, self.image, {}, self.records if records is None else records,
            frames.CONFIRM, PROLOGUE if prologue is None else prologue, [EPILOGUE], locals_count, saved)

    def test_original_frame_has_unset_width_local_three_saves_and_no_arguments(self):
        self.assertEqual(self.verify(), (0, 466, 1, 0, 780))
        self.assertIn((RVA, 466, 1, 0, 780), self.records)

    def test_partial_or_changed_bodies_cannot_qualify_debug_metadata(self):
        for code in [self.code[:-1], self.code[:0x9b] + b'\x90' + self.code[0x9c:]]:
            with self.subTest(size=len(code)), self.assertRaisesRegex(ValueError, 'complete matching'):
                self.verify(code=code)

    def test_changed_fpo_locals_saves_or_prologue_cannot_bind(self):
        for field in range(1, 5):
            records = list(self.records); index = next(i for i, r in enumerate(records) if r[0] == RVA)
            row = list(records[index]); row[field] ^= 1; records[index] = tuple(row)
            with self.subTest(field=field), self.assertRaises(ValueError): self.verify(records=records)
        for kwargs in [dict(locals_count=0), dict(saved=('esi', 'edi')),
                       dict(prologue=PROLOGUE[:-1]), dict(prologue=PROLOGUE[:-1] + [('mov', 'esi, dword ptr [0x563d44]')])]:
            with self.subTest(kwargs=kwargs), self.assertRaises(ValueError): self.verify(**kwargs)

    def test_frame_registry_cannot_omit_the_adopted_dialog(self):
        with self.assertRaisesRegex(ValueError, 'Missing original race frame'):
            frames.bind_race_frames(b'fixture', {k: None for k in frames.RACE_REGIONS if k != frames.CONFIRM})

    def test_c_routines_require_the_compilers_original_frame(self):
        for name in (frames.LAP_SYMBOL, frames.NOTIFY_ADD):
            with self.subTest(symbol=name):
                rva, size, arguments = frames.RACE_REGIONS[name]
                record = next(row for row in FPO.iter_unpack(debug_overlay(self.original)[2]) if row[0] == rva)
                expected = (0, *record[1:])
                fixture = fpo_fixture([(name, (rva, size))])
                emitted = bind_compiler_frame(fixture, name, (0, size, 0, 3, 0), expected)
                with patch.dict(frames.RACE_REGIONS, {name: (rva, size, arguments)}, clear=True):
                    self.assertEqual(frames.bind_race_frames(emitted, {name: expected}), emitted)
                    placeholder = bind_compiler_frame(emitted, name, expected, (0, size, 0, arguments, 0))
                    with self.assertRaisesRegex(ValueError, 'Unexpected compiler FPO'):
                        frames.bind_race_frames(placeholder, {name: expected})

    def test_linked_relative_placement_keeps_the_fourteen_byte_original_gap(self):
        result = frames.verify_linked_hud(self.original, self.original, self.symbols)
        self.assertEqual(result[frames.CONFIRM], dict(original_rva=RVA, linked_rva=RVA, padding_bytes=14))
        for name in [frames.CONFIRM, '_Race_UpdateResultsUi']:
            changed = {k: dict(v) for k, v in self.symbols.items()}; changed[name]['address'] += 1
            with self.subTest(symbol=name), self.assertRaisesRegex(ValueError, 'relative placement'):
                frames.verify_linked_hud(self.original, self.original, changed)

    def test_missing_linked_padding_or_function_identity_fails(self):
        raw = bytearray(self.original); raw[self.image.get_offset_from_rva(RVA + SIZE)] = 0
        with self.assertRaisesRegex(ValueError, 'relative placement'):
            frames.verify_linked_hud(self.original, bytes(raw), self.symbols)
        changed = {k: dict(v) for k, v in self.symbols.items()}; changed[frames.CONFIRM]['function'] = False
        with self.assertRaisesRegex(ValueError, 'relative placement'):
            frames.verify_linked_hud(self.original, self.original, changed)


if __name__ == '__main__': unittest.main()
