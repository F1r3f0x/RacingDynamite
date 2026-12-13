import json
from pathlib import Path
import struct
import sys
import unittest

import pefile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from race_loader_text import verify_model_formats, END, READERS, START, verify_linked
from windows_tracking import load_target


class RaceLoaderTextTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.raw = load_target()
        cls.image = pefile.PE(data=cls.raw)
        cls.definitions = json.loads((ROOT / 'decomp/matching.json').read_text())['global_symbols']
        cls.symbols = {name: dict(address=field['va'], function=False, owner='race.obj')
                       for name, field in cls.definitions.items()
                       if name.startswith('??_C@') and START <= field['va'] < END}
        cls.symbols.update({name: dict(address=cls.image.OPTIONAL_HEADER.ImageBase + rva,
                                       function=True, owner=owner)
                            for name, (owner, rva, _) in READERS.items()})

    def test_original_window_and_shared_error_consumers(self):
        proof = verify_linked(self.raw, self.raw, self.symbols, self.definitions)
        self.assertEqual((proof['initialized_bytes'], proof['strings'],
                          proof['readers'], proof['pushes']), (364, 30, 8, 57))

    def test_zero_cells_and_physical_order(self):
        changed = bytearray(self.raw)
        changed[self.image.get_offset_from_rva(0x98a93)] = 1
        with self.assertRaisesRegex(ValueError, 'zero cells'):
            verify_linked(self.raw, bytes(changed), self.symbols, self.definitions)
        symbols = dict(self.symbols)
        name = next(k for k, v in symbols.items() if v['address'] == 0x498a74)
        symbols[name] = {**symbols[name], 'address': 0x498a94}
        with self.assertRaisesRegex(ValueError, 'order or spacing'):
            verify_linked(self.raw, self.raw, symbols, self.definitions)

    def test_retargeted_and_interior_push_operands(self):
        # Keep the HIGHLOW site and PUSH instruction. Only the destination changes.
        site = self.image.get_offset_from_rva(0x18de4)
        self.assertEqual(struct.unpack_from('<I', self.raw, site)[0], 0x498a94)
        for va in (0x498a64, 0x498a95):
            with self.subTest(va=va):
                changed = bytearray(self.raw)
                struct.pack_into('<I', changed, site, va)
                with self.assertRaises(ValueError):
                    verify_linked(self.raw, bytes(changed), self.symbols, self.definitions)

    def test_model_tables_and_all_format_operands(self):
        symbols = dict(self.symbols)
        for name, va in (('_g_racePlacementFormats', 0x498b78), ('_g_raceMeshFormats', 0x498b98)):
            symbols[name] = dict(function=False, owner='track_placements.obj', address=va)
        symbols['_Race_InitTrackModelGroups'] = dict(function=True, owner='track_placements.obj',
                                                   address=0x420090)
        proof = verify_model_formats(self.raw, self.raw, symbols)
        self.assertEqual((proof['initialized_bytes'], proof['strings'], proof['pushes']), (60, 4, 4))
        for rva, replacement in ((0x98b86, b'X'), (0x19c7c, struct.pack('<I', 0x498ba4))):
            with self.subTest(rva=rva):
                data = bytearray(self.raw)
                offset = self.image.get_offset_from_rva(rva)
                data[offset:offset + len(replacement)] = replacement
                with self.assertRaises(ValueError):
                    verify_model_formats(self.raw, bytes(data), symbols)

    def test_track_model_traversal_requires_three_saved_registers(self):
        from windows_debug import FPO, debug_overlay
        symbols = dict(self.symbols)
        symbols.update({
            '_g_racePlacementFormats': dict(function=False, owner='track_placements.obj', address=0x498b78),
            '_g_raceMeshFormats': dict(function=False, owner='track_placements.obj', address=0x498b98),
            '_Race_InitTrackModelGroups': dict(function=True, owner='track_placements.obj', address=0x420090),
        })
        payload = debug_overlay(self.raw)[2]
        frame = FPO.pack(0x20090, 78, 0, 0, 0x303)
        self.assertEqual(payload.count(frame), 1)
        data = bytearray(self.raw)
        start = self.raw.index(payload) + payload.index(frame)
        FPO.pack_into(data, start, 0x20090, 78, 0, 0, 0)
        with self.assertRaisesRegex(ValueError, 'track model frame'):
            verify_model_formats(self.raw, bytes(data), symbols)
