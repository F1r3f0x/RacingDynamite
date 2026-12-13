from pathlib import Path
from types import SimpleNamespace
import struct
import sys
import unittest
from unittest.mock import patch

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import lisa_perspective_frame
from windows_debug import (FPO, debug_overlay, pdb_identity, require_fpo_absence, verify,
                           verify_compiler_fpo_absence, verify_linked_fpo_absence)
from windows_tracking import load_target


class WindowsDebugTests(unittest.TestCase):
    def test_perspective_fpo_requires_native_saves_and_stack_extent(self):
        _, raw = load_target()
        image = pefile.PE(data=raw)
        rva = lisa_perspective_frame.RVA
        code = image.get_data(rva, lisa_perspective_frame.SIZE)
        va = image.OPTIONAL_HEADER.ImageBase + rva
        self.assertEqual(lisa_perspective_frame.original_frame(raw, code, va), (0, 847, 12, 0, 0x1420))
        corrupted = code[:31] + b'\x90' + code[32:]
        with self.assertRaisesRegex(ValueError, 'frame instructions differ'):
            lisa_perspective_frame.original_frame(raw, corrupted, va)

    def test_original_overlay_extents(self):
        _, raw = load_target()
        name, cv, frames = debug_overlay(raw)
        self.assertEqual(name, 'd:\\projects\\ignition/Ign_win.exe')
        self.assertEqual((len(cv), len(frames)), (49, 1012 * 16))
        image = pefile.PE(data=raw)
        offset = image.DIRECTORY_ENTRY_DEBUG[1].struct.get_file_offset()
        bad = bytearray(raw)
        struct.pack_into('<I', bad, offset + 24, len(raw) - 16)
        with self.assertRaisesRegex(ValueError, 'extent'):
            debug_overlay(bytes(bad))
        with self.assertRaisesRegex(ValueError, 'after linker'):
            debug_overlay(raw[:-1] + b'x')

    def test_consistent_debug_times_still_need_to_match_original_build_time(self):
        _, original = load_target()
        image = pefile.PE(data=original)
        changed = bytearray(original)
        for header in [image.FILE_HEADER] + [entry.struct for entry in image.DIRECTORY_ENTRY_DEBUG]:
            struct.pack_into('<I', changed, header.get_field_absolute_offset('TimeDateStamp'), 1)
        _, cv, _ = debug_overlay(changed)
        with patch('windows_debug.pdb_identity', return_value=cv[8:16]):
            with self.assertRaisesRegex(ValueError, 'COFF timestamp differs from original'):
                verify(original, bytes(changed), b'', {}, {}, [], require_original_timestamp=True)

    def test_matching_exe_and_pdb_must_also_have_the_original_identity(self):
        _, original = load_target()
        image = pefile.PE(data=original)
        record = image.DIRECTORY_ENTRY_DEBUG[2].struct.PointerToRawData
        for field in (8, 12):
            with self.subTest(field=field):
                changed = bytearray(original)
                changed[record + field] ^= 1
                _, cv, _ = debug_overlay(changed)
                with patch('windows_debug.pdb_identity', return_value=cv[8:16]):
                    with self.assertRaisesRegex(ValueError, 'CodeView signature or age'):
                        verify(original, bytes(changed), b'', {}, {}, [])

    def test_misc_reserved_bytes_are_checked(self):
        _, raw = load_target()
        offset = pefile.PE(data=raw).DIRECTORY_ENTRY_DEBUG[0].struct.PointerToRawData
        bad = bytearray(raw)
        bad[offset + 9:offset + 12] = b'ame'
        with self.assertRaisesRegex(ValueError, 'Malformed MISC'):
            debug_overlay(bytes(bad))

    def test_info_stream_follows_directory_pages(self):
        page = 1024
        data = bytearray(4 * page)
        data[:44] = b'Microsoft C/C++ program database 2.00\r\n\x1aJG\0\0'
        struct.pack_into('<IHHI', data, 44, page, 1, 4, 24)
        struct.pack_into('<H', data, 60, 2)
        struct.pack_into('<5I2H', data, 2*page, 2, 12, 0, 12, 0, 1, 3)
        struct.pack_into('<III', data, 3*page, 19950623, 321, 5)
        self.assertEqual(pdb_identity(data), struct.pack('<II', 321, 5))
        struct.pack_into('<H', data, 2*page+22, 4)
        with self.assertRaisesRegex(ValueError, 'outside'):
            pdb_identity(data)


class NativeFrameAbsenceTests(unittest.TestCase):
    symbol = '_Menu_ExecuteRasterCommands'
    rva, size = 0xc720, 32

    def fixture(self, placeholder=None, removed=False):
        symbols = {0: dict(name=self.symbol, section=1, type=0x20)}
        sections = [dict(data=b'x' * self.size, flags=0x60001020, relocations=[])]
        names = [b'.text$mn']
        if placeholder is not None:
            symbols[1] = dict(name=placeholder, section=1, type=0)
            names.append(b'.debug$F')
            sections.append(dict(data=FPO.pack(0, self.size, 0, 1, 0),
                                 flags=0x42101048 | (0x800 if removed else 0),
                                 relocations=[(0, placeholder, 7)]))
        return SimpleNamespace(symbols=symbols, sections=sections,
                               function=lambda name: (sections[0]['data'], []),
                               take=lambda offset, size: names[(offset - 20) // 40])

    def test_native_ebp_bridge_has_no_original_or_compiler_fpo(self):
        _, original = load_target()
        proof = verify_compiler_fpo_absence(self.fixture(), original,
                                            self.symbol, self.rva, self.size)
        self.assertEqual(proof['source_FPO_records'], 0)

    def test_direct_alias_and_removed_placeholders_are_rejected(self):
        _, original = load_target()
        for name in (self.symbol, 'same_section_alias'):
            for removed in (False, True):
                with self.subTest(name=name, removed=removed):
                    with self.assertRaisesRegex(ValueError, 'placeholder'):
                        verify_compiler_fpo_absence(self.fixture(name, removed), original,
                                                   self.symbol, self.rva, self.size)

    def test_original_frame_starting_before_function_still_overlaps(self):
        with patch('windows_debug.debug_overlay', return_value=(None, None,
                   FPO.pack(self.rva - 1, 2, 0, 0, 0))):
            with self.assertRaisesRegex(ValueError, 'complete function'):
                require_fpo_absence(b'', self.rva, self.size)

    def test_complete_source_extent_is_required(self):
        _, original = load_target()
        with self.assertRaisesRegex(ValueError, 'complete function extent'):
            verify_compiler_fpo_absence(self.fixture(), original,
                                       self.symbol, self.rva, self.size - 1)

    def test_linked_absence_requires_actual_function_owner(self):
        _, original = load_target()
        entry = dict(address=0x400000 + self.rva, function=True, owner='menu.obj')
        proof = verify_linked_fpo_absence(original, original, {self.symbol: entry},
                                         self.symbol, self.rva, self.size, 'menu.obj')
        self.assertEqual(proof['linked_FPO_records'], 0)
        for fault in ('owner', 'function', 'address'):
            with self.subTest(fault=fault):
                changed = dict(entry)
                changed[fault] = {'owner': 'foreign.obj', 'function': False, 'address': 0}[fault]
                with self.assertRaises(ValueError):
                    verify_linked_fpo_absence(original, original, {self.symbol: changed},
                                             self.symbol, self.rva, self.size, 'menu.obj')

    def test_linked_overlapping_record_is_rejected(self):
        _, original = load_target()
        entry = dict(address=0x400000 + self.rva, function=True, owner='menu.obj')
        with patch('windows_debug.debug_overlay', side_effect=[(None, None, b''),
                   (None, None, FPO.pack(self.rva - 1, 2, 0, 0, 0))]):
            with self.assertRaisesRegex(ValueError, 'complete function'):
                verify_linked_fpo_absence(original, original, {self.symbol: entry},
                                         self.symbol, self.rva, self.size, 'menu.obj')
