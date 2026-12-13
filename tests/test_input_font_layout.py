"""Regressions for the writable span crossed by negative keyboard-table indices."""
import sys
import unittest
from pathlib import Path

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import input_font_layout as layout
from windows_tracking import load_target


class InputFontLayoutTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.raw = load_target()
        cls.image = pefile.PE(data=cls.raw)
        base = cls.image.OPTIONAL_HEADER.ImageBase

        def row(rva, owner, function):
            section = cls.image.get_section_by_rva(rva)
            return dict(address=base + rva, function=function, owner=owner,
                        segment=cls.image.sections.index(section) + 1,
                        offset=rva-section.VirtualAddress)

        cls.symbols = {name: row(layout.TIMER_VA-base+offset, owner, False)
                       for name, (offset, owner) in layout.DATA.items()}
        cls.symbols.update({name: row(rva, owner, True)
                            for name, (rva, _, owner, _) in layout.READERS.items()})

    def test_complete_native_span_and_all_references(self):
        result = layout.verify_linked(self.raw, self.raw, self.symbols)
        self.assertEqual((result['initialized_bytes'], result['readers'], result['references']),
                         (128, 8, 15))
        displaced = dict(self.symbols)
        name = '_g_nativeCharacterMap'
        displaced[name] = dict(displaced[name], address=displaced[name]['address']+4)
        with self.assertRaisesRegex(ValueError, 'spacing'):
            layout.verify_linked(self.raw, self.raw, displaced)

    def test_damaged_separator_and_changed_reader_rejected(self):
        offset = self.image.get_offset_from_rva(layout.TIMER_VA - self.image.OPTIONAL_HEADER.ImageBase + 92)
        changed = bytearray(self.raw)
        changed[offset] = 255
        with self.assertRaisesRegex(ValueError, 'contents'):
            layout.verify_linked(self.raw, bytes(changed), self.symbols)
        # Redirect the native keyboard lookup to the other end of the timer pair.
        changed = bytearray(self.raw)
        operand = self.image.get_offset_from_rva(0x560e0 + 0xb)
        changed[operand:operand+4] = (layout.TIMER_VA + 4).to_bytes(4, 'little')
        with self.assertRaisesRegex(ValueError, 'reference'):
            layout.verify_linked(self.raw, bytes(changed), self.symbols)

    def test_original_display_accesses_include_both_mode_switches(self):
        from windows_debug import FPO, debug_overlay
        frames = {rva: size for rva, size, *_ in FPO.iter_unpack(debug_overlay(self.raw)[2])}
        roots = {name: (rva, frames[rva])
                 for name, (_, rva, _) in layout.DISPLAY_READERS.items()}
        accesses = layout.mode_references(self.image, layout.TIMER_VA-8, roots)
        startup = accesses['_Game_InitResources']
        self.assertEqual([offset for offset, access in startup],
                         [156, 144, 148, 152, 144, 148, 152, 156])
        self.assertEqual(sum(map(len, accesses.values())), 75)
        # The two version strings have no relocated readers in the original.
        damaged = bytearray(self.raw)
        operand = self.image.get_offset_from_rva(0x17f03)
        damaged[operand:operand+4] = (layout.TIMER_VA-8).to_bytes(4, 'little')
        with self.assertRaisesRegex(ValueError, 'Invalid access'):
            layout.mode_references(pefile.PE(data=bytes(damaged)), layout.TIMER_VA-8, roots)
