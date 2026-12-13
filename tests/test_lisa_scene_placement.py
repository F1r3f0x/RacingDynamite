"""The scene entry groups require real original and linked INT3 padding."""

from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from lisa_scene_placement import align_object, original_groups, verify_linked
from matching_core import Coff
from windows_tracking import load_target

ROOT = Path(__file__).resolve().parents[1]


def object_fixture(alignment=1, code=b'\xc3', section=b'.text', name=b'_fixture'):
    """Synthetic one-instruction COFF for metadata tests; never a production input."""
    return (struct.pack('<HHIIIHH', 0x14c, 1, 0, 60 + len(code), 1, 0, 0)
            + section.ljust(8, b'\0')
            + struct.pack('<IIIIIIHHI', 0, 0, len(code), 60, 0, 0, 0, 0,
                          0x60001020 | (alignment << 20)) + code
            + name.ljust(8, b'\0') + struct.pack('<IhHBB', 0, 1, 0x20, 2, 0)
            + struct.pack('<I', 4))


class LisaScenePlacementTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target(ROOT)
        cls.recipe = json.loads((ROOT / 'decomp/code_order.json').read_text())
        cls.groups = original_groups(cls.recipe, cls.original)
        pe = pefile.PE(data=cls.original, fast_load=True)
        cls.symbols = {
            row['symbol']: dict(address=pe.OPTIONAL_HEADER.ImageBase + row['rva'], function=True)
            for group in cls.groups for row in group
        }
        cls.gap_offsets = [pe.get_offset_from_rva(previous['rva'] + previous['byte_size'])
                           for group in cls.groups for previous, current in zip(group, group[1:])
                           if current['rva'] > previous['rva'] + previous['byte_size']]

    def test_original_layout_verifies_all_59_entries_and_427_gap_bytes(self):
        results = verify_linked(self.groups, self.original, self.symbols)
        self.assertEqual([(row['entries'], row['verified_gap_bytes'], row['verified_extent']) for row in results],
                         [(33, 233, 20123), (4, 40, 1455), (18, 153, 11785),
                          (2, 1, 1236), (2, 0, 87)])

    def test_original_and_linked_fill_must_agree(self):
        for offset in self.gap_offsets:
            damaged = bytearray(self.original)
            damaged[offset] = 0x90
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'Original LISA entry alignment'):
                original_groups(self.recipe, bytes(damaged))
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'Linked LISA entry spacing or padding'):
                verify_linked(self.groups, bytes(damaged), self.symbols)

    def test_extended_groups_require_indexed_batch_blend_and_shadow_entries(self):
        self.assertEqual([row['rva'] for row in self.groups[1]],
                         [0x4b5e0, 0x4b690, 0x4b770, 0x4b980])
        self.assertEqual(self.groups[2][0]['rva'], 0x4c2e0)
        self.assertEqual(len(self.groups[2]), 18)
        for rva in [0x4b770, 0x4b980, 0x4c2e0, 0x4c610, 0x4cb20, 0x4cf00]:
            recipe = deepcopy(self.recipe)
            recipe['regions'] = [row for row in recipe['regions'] if row['rva'] != rva]
            with self.subTest(rva=hex(rva)), self.assertRaisesRegex(ValueError, 'Incomplete original'):
                original_groups(recipe, self.original)

    def test_shifted_linker_map_entry_is_rejected(self):
        for group in self.groups:
            symbol = group[-1]['symbol']
            for offset in [1, 16]:
                altered = self.symbols | {symbol: dict(self.symbols[symbol], address=self.symbols[symbol]['address'] + offset)}
                with self.subTest(symbol=symbol, offset=offset), self.assertRaisesRegex(ValueError, 'Linked LISA entry spacing or padding'):
                    verify_linked(self.groups, self.original, altered)
            altered = self.symbols | {symbol: dict(self.symbols[symbol], function=False)}
            with self.subTest(symbol=symbol), self.assertRaisesRegex(ValueError, 'Linked LISA entry spacing or padding'):
                verify_linked(self.groups, self.original, altered)

    def test_incomplete_or_foreign_original_groups_are_rejected(self):
        for group in self.groups:
            for mutation in ['omit', 'duplicate', 'source', 'extent']:
                recipe = deepcopy(self.recipe)
                row = next(r for r in recipe['regions'] if r['rva'] == group[0]['rva'])
                if mutation == 'omit': recipe['regions'].remove(row)
                elif mutation == 'duplicate': recipe['regions'].append(dict(row))
                elif mutation == 'source': row['source'] = 'decomp/src/foreign.c'
                else: row['byte_size'] += 16
                with self.subTest(first=hex(group[0]['rva']), mutation=mutation), self.assertRaises(ValueError):
                    original_groups(recipe, self.original)

    def align_fixture(self, raw):
        image = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000),
                                get_data=lambda rva, size: b'\xc3' if (rva, size) == (0x1000, 1) else b'')
        groups = [[dict(source='decomp/src/lisa3d.c', symbol='_fixture', rva=0x1000, byte_size=1)]]
        with patch('lisa_scene_placement.pefile.PE', return_value=image):
            return align_object(raw, 'decomp/src/lisa3d.c', groups, b'synthetic image', {'_fixture': 0x401000})

    def test_alignment_binding_changes_only_the_coff_alignment_flag(self):
        raw = object_fixture(); aligned, changes = self.align_fixture(raw)
        before, after = Coff(raw), Coff(aligned)
        self.assertEqual(changes, {'_fixture': dict(original_rva=0x1000, compiler_alignment=1, linker_alignment=16)})
        self.assertEqual({i for i, (a, b) in enumerate(zip(raw, aligned)) if a != b}, {58})
        self.assertEqual(len(raw), len(aligned))
        self.assertEqual(before.symbols, after.symbols)
        self.assertEqual(before.sections[0]['data'], after.sections[0]['data'])
        self.assertEqual(before.sections[0]['relocations'], after.sections[0]['relocations'])
        self.assertEqual(before.sections[0]['flags'] ^ after.sections[0]['flags'], 0x00400000)

    def test_already_aligned_object_is_unchanged(self):
        raw = object_fixture(alignment=5)
        self.assertEqual(self.align_fixture(raw), (raw, {}))

    def test_unsupported_partial_or_foreign_object_cannot_supply_padding(self):
        bad = [object_fixture(alignment=a) for a in [0, 2, 4, 15]]
        bad += [object_fixture(code=b'\x90'), object_fixture(code=b'\xc3\x90'),
                object_fixture(section=b'.raster'), object_fixture(name=b'_other')]
        for raw in bad:
            with self.subTest(raw=raw.hex()), self.assertRaises(ValueError):
                self.align_fixture(raw)
