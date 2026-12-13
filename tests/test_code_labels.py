"""Adversarial COFF label placement: every byte and relocation still matters."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from matching_core import Coff, compare_function
from verify_matching import placed_region


def labelled_coff(value=5, label_section=1, storage=6, duplicate=False,
                  unreferenced_end=False, addend=0, opcode=0x68,
                  flags=0x1020, function='_test', foreign_duplicate=False):
    code = bytes([opcode]) + struct.pack('<I', addend) + b'\xc3'
    count = 2 if label_section == 2 or foreign_duplicate else 1
    start = 20 + count * 40
    extra = b'data' if count == 2 else b''
    relptr = start + len(code) + len(extra)
    symbols = [(function, 0, 1, 0x20, 2), ('Lcase', value, label_section, 0, storage)]
    if foreign_duplicate:
        symbols.append(('Lcase', 0, 2, 0, 6))
    if duplicate:
        symbols.append(('Lcase', value, label_section, 0, storage))
    if unreferenced_end:
        symbols.append(('Lend', len(code), 1, 0, 6))
    header = struct.pack('<HHIIIHH', 0x14c, count, 0, relptr + 10, len(symbols), 0, 0)
    section = b'.text\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, len(code), start,
                                                   relptr, 0, 1, 0, flags)
    if count == 2:
        section += b'.data\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, 4, start + len(code),
                                                       0, 0, 0, 0, 0xc0000040)
    table = b''.join(name.encode().ljust(8, b'\0') + struct.pack('<IhHBB', val, sec, typ, cls, 0)
                     for name, val, sec, typ, cls in symbols)
    return header + section + code + extra + struct.pack('<IIH', 1, 2 if foreign_duplicate else 1, 6) + table + struct.pack('<I', 4)


class CodeLabelTests(unittest.TestCase):
    def compare(self, **kwargs):
        obj = Coff(labelled_coff(**kwargs))
        rebuilt, symbols = placed_region(obj, '_test', 0x401000, 6, {})
        original = b'\x68' + struct.pack('<I', 0x401005) + b'\xc3'
        return compare_function(original, rebuilt[0], 0x401000, rebuilt[1], symbols)

    def test_actual_local_target_matches(self):
        self.assertEqual(self.compare()['state'], 'relocation_match')

    def test_wrong_label_offset_remains_different(self):
        self.assertEqual(self.compare(value=4)['state'], 'different')

    def test_wrong_addend_remains_different(self):
        self.assertEqual(self.compare(addend=1)['state'], 'different')

    def test_changed_opcode_remains_different(self):
        self.assertEqual(self.compare(opcode=0xb8)['state'], 'different')

    def test_foreign_section_is_not_placed_implicitly(self):
        self.assertEqual(self.compare(value=0, label_section=2)['state'], 'blocked')

    def test_undefined_external_is_not_placed_implicitly(self):
        self.assertEqual(self.compare(value=0, label_section=0, storage=2)['state'], 'blocked')

    def test_referenced_end_label_is_rejected(self):
        with self.assertRaises(ValueError):
            self.compare(value=6)

    def test_beyond_end_label_is_rejected(self):
        with self.assertRaises(ValueError):
            self.compare(value=7)

    def test_duplicate_label_is_rejected(self):
        with self.assertRaises(ValueError):
            self.compare(duplicate=True)

    def test_foreign_duplicate_cannot_redirect_to_a_local_namesake(self):
        with self.assertRaises(ValueError):
            self.compare(foreign_duplicate=True)

    def test_unreferenced_debug_end_does_not_supply_a_target(self):
        self.assertEqual(self.compare(unreferenced_end=True)['state'], 'relocation_match')
        self.assertNotIn('Lend', Coff(labelled_coff(unreferenced_end=True)).code_labels('_test', 0x401000))

    def test_explicit_conflicting_address_cannot_override_local_layout(self):
        with self.assertRaises(ValueError):
            placed_region(Coff(labelled_coff()), '_test', 0x401000, 6, {'Lcase': 0x500000})

    def test_private_names_do_not_leak_between_objects(self):
        globals_ = {}
        _, first = placed_region(Coff(labelled_coff()), '_test', 0x401000, 6, globals_)
        _, second = placed_region(Coff(labelled_coff(function='_other')), '_other', 0x402000, 6, globals_)
        self.assertEqual(first['Lcase'], 0x401005)
        self.assertEqual(second['Lcase'], 0x402005)
        self.assertEqual(globals_, {})

    def test_wrong_extent_cannot_use_label_placement_to_trim_a_section(self):
        obj = Coff(labelled_coff())
        rebuilt, symbols = placed_region(obj, '_test', 0x401000, 5, {})
        self.assertNotIn('Lcase', symbols)
        self.assertEqual(compare_function(b'\x90' * 5, rebuilt[0], 0x401000,
                                          rebuilt[1], symbols)['state'], 'different')

    def test_non_comdat_stays_rejected(self):
        with self.assertRaises(ValueError):
            self.compare(flags=0x20)

    def test_address_space_overflow_is_rejected(self):
        with self.assertRaises(ValueError):
            Coff(labelled_coff()).code_labels('_test', 0xffffffff)


if __name__ == '__main__':
    unittest.main()
