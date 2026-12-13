import sys
import struct
import unittest
from pathlib import Path

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from vendor_common_layout import FIELDS, FONT_ENDS, READERS, START, order_suffix, verify_linked
from windows_tracking import load_target
from import_thunks import relocated_operands


class VendorCommonLayoutTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw = load_target()[1]
        pe = pefile.PE(data=cls.raw, fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        cls.symbols = {n: dict(address=START + off, owner='<common>', function=False)
                       for n, off, _ in FIELDS}
        for n, (rva, owner, _) in READERS.items():
            cls.symbols[n] = dict(address=base + rva, owner=owner, function=True)
        for n, (rva, _) in FONT_ENDS.items():
            cls.symbols[n] = dict(address=base + rva, owner='font.obj', function=True)
        for n, va in (('_Ignition_ZeroFillRegion', 0x4bcd60), ('_Ignition_ZeroFillTail', 0x4bce00)):
            cls.symbols[n] = dict(address=va, owner='windows_zero_fill.obj', function=False)
        cls.symbols['_g_fonts'] = dict(address=0x63f2e0, owner='windows_zero_fill.obj', function=False)
        cls.symbols['_exit'] = dict(address=0x4697e0, owner='LIBC:crt0dat.obj', function=True)
        cls.symbols['__iob'] = dict(address=0x4bb170, owner='LIBC:_file.obj', function=False)

    def test_original_common_extent_and_font_end(self):
        r = verify_linked(self.raw, self.raw, self.symbols)
        self.assertEqual((r['extent'], r['common_bytes'], r['runtime_references'],
                          r['font_end_references'], r['linked_distance_from_font_end']), (4384, 4380, 99, 3, 0))
        self.assertEqual(['_' + n for n in order_suffix().decode().splitlines()], [n for n, _, _ in FIELDS])

    def test_rejects_reordered_common(self):
        s = dict(self.symbols)
        s['__nhandle'] = dict(s['__nhandle'], address=START + 0x104)
        with self.assertRaisesRegex(ValueError, 'common order'):
            verify_linked(self.raw, self.raw, s)

    def test_rejects_incorrect_font_bounds(self):
        s = dict(self.symbols)
        s['_g_fonts'] = dict(s['_g_fonts'], address=0x63f2e4)
        with self.assertRaisesRegex(ValueError, 'font address'):
            verify_linked(self.raw, self.raw, s)

    def test_rejects_changed_reference_outside_selected_reader_samples(self):
        pe = pefile.PE(data=self.raw)
        selected = {rva + off for rva, _, fields in READERS.values() for off, _ in fields}
        selected.update(rva + off for rva, off in FONT_ENDS.values())
        site = next(site for site in relocated_operands(pe)
                    if site not in selected and pe.get_dword_at_rva(site) == START)
        changed = bytearray(self.raw)
        struct.pack_into('<I', changed, pe.get_offset_from_rva(site), START + 4)
        with self.assertRaisesRegex(ValueError, 'reference inventory differs'):
            verify_linked(self.raw, bytes(changed), self.symbols)

    def test_rejects_wrong_owner_or_an_extra_common_allocation(self):
        for fault in ('owner', 'extra'):
            symbols = dict(self.symbols)
            if fault == 'owner':
                symbols['__bufin'] = dict(symbols['__bufin'], owner='game.obj')
            else:
                symbols['_spare'] = dict(address=START + 4384, owner='<common>', function=False)
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                verify_linked(self.raw, self.raw, symbols)
