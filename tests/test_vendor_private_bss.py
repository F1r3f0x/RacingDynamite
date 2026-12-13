from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from import_thunks import relocated_operands
from matching_core import Coff
from matching_build import toolchain
from build_directplay_imports import archive_records
from vendor_private_bss import MEMBERS, START, END, audit_lane, inputs, verify_linked
from vendor_private_bss import selection_arguments, verify_production_linked
from windows_tracking import load_target


class VendorPrivateBssTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw = load_target()[1]
        cls.members, cls.providers, _ = inputs()
        cls.symbols = {}
        for name, _, _, section, address, _, anchors in MEMBERS:
            for symbol, provider in anchors:
                cls.symbols[symbol] = dict(address=0x400000 + cls.providers[provider]['rva'],
                                           owner='LIBC:' + name, function=True)
            for symbol in cls.members[name].symbols.values():
                if symbol['section'] == section and symbol['storage'] == 2:
                    cls.symbols[symbol['name']] = dict(address=address + symbol['value'],
                                                      owner='LIBC:' + name, function=False)

    def test_all_original_contributions_and_incoming_references(self):
        result = verify_linked(self.raw, self.raw, self.symbols)
        self.assertEqual((result['original']['contribution_bytes'], result['original']['span_bytes'],
                          result['original']['alignment_bytes'], result['original']['references']),
                         (505, 528, 23, 66))
        self.assertTrue(result['exact_original_placement'])
        self.assertTrue(result['original_relative_layout'])
        self.assertTrue(result['original_member_order'])
        self.assertEqual(result['source_reconstruction_credit'], 0)

    def test_changed_nonrelocated_code_is_rejected(self):
        pe = pefile.PE(data=self.raw)
        changed = bytearray(self.raw)
        changed[pe.get_offset_from_rva(self.providers['_setargv']['rva'])] ^= 1
        with self.assertRaisesRegex(ValueError, 'code contribution differs'):
            audit_lane(bytes(changed), self.members, self.providers, self.symbols)

    def test_inconsistent_private_address_is_rejected(self):
        pe = pefile.PE(data=self.raw)
        changed = bytearray(self.raw)
        site = next(r for r in relocated_operands(pe) if pe.get_dword_at_rva(r) == START)
        struct.pack_into('<I', changed, pe.get_offset_from_rva(site), START + 4)
        with self.assertRaisesRegex(ValueError, 'address/reference correspondence differs'):
            audit_lane(bytes(changed), self.members, self.providers, self.symbols)

    def test_unsampled_incoming_reference_into_alignment_gap_is_rejected(self):
        pe = pefile.PE(data=self.raw)
        changed = bytearray(self.raw)
        # An unrelated real font-bound operand becomes an extra private-gap read.
        struct.pack_into('<I', changed, pe.get_offset_from_rva(0x56180 + 0x5a), START + 8)
        with self.assertRaisesRegex(ValueError, 'incoming reference inventory differs'):
            audit_lane(bytes(changed), self.members, self.providers, self.symbols)

    def test_wrong_code_or_public_data_identity_is_rejected(self):
        for symbol in ('__callnewh', '?_pnhHeap@@3P6AHI@ZA'):
            symbols = dict(self.symbols)
            symbols[symbol] = dict(symbols[symbol], owner='game.obj')
            with self.subTest(symbol=symbol), self.assertRaisesRegex(ValueError, 'owner'):
                audit_lane(self.raw, self.members, self.providers, symbols)

    def test_game_alias_inside_private_storage_is_rejected(self):
        symbols = dict(self.symbols)
        symbols['_game_view'] = dict(address=END - 4, owner='windows_zero_fill.obj', function=False)
        with self.assertRaisesRegex(ValueError, 'overlaps private runtime BSS'):
            audit_lane(self.raw, self.members, self.providers, symbols)

    def test_conflicting_shared_code_anchor_is_rejected(self):
        symbols = dict(self.symbols)
        symbols['__fload'] = dict(symbols['__fload'], address=symbols['__fload']['address'] + 1)
        with self.assertRaisesRegex(ValueError, 'Conflicting complete library code contribution'):
            audit_lane(self.raw, self.members, self.providers, symbols)

    def test_coherent_wrong_order_remains_diagnostic_but_not_production(self):
        pe = pefile.PE(data=self.raw)
        changed = bytearray(self.raw)
        for site in relocated_operands(pe):
            value = pe.get_dword_at_rva(site)
            if START <= value < START+8:
                value += 4 if value < START+4 else -4
                struct.pack_into('<I', changed, pe.get_offset_from_rva(site), value)
        symbols = {name:dict(item) for name,item in self.symbols.items()}
        for item in symbols.values():
            if not item['function'] and START <= item['address'] < START+8:
                item['address'] += 4 if item['address'] < START+4 else -4
        diagnostic = verify_linked(self.raw, bytes(changed), symbols)
        self.assertFalse(diagnostic['original_member_order'])
        self.assertEqual(diagnostic['linked']['references'], 66)
        self.assertEqual(diagnostic['linked']['span_bytes'], 528)
        with self.assertRaisesRegex(ValueError, 'member order differs'):
            verify_production_linked(self.raw, bytes(changed), symbols)

    def test_production_order_guard_keeps_underlying_code_check(self):
        pe = pefile.PE(data=self.raw)
        changed = bytearray(self.raw)
        changed[pe.get_offset_from_rva(self.providers['_setargv']['rva'])] ^= 1
        with self.assertRaisesRegex(ValueError, 'code contribution differs'):
            verify_production_linked(self.raw, bytes(changed), self.symbols)


class VendorPrivateBssOrderPolicyTests(unittest.TestCase):
    def test_selection_follows_authenticated_original_member_order(self):
        members, providers, _ = inputs()
        native = audit_lane(load_target()[1], members, providers)
        expected = [r['member'] for r in sorted(native['members'], key=lambda r:r['address'])]
        selected = selection_arguments()
        actual = []
        for argument in selected:
            symbol = argument.removeprefix('/INCLUDE:')
            actual.extend(name for name, coff in members.items()
                          if any(s['name']==symbol and s['section']>0 and s['storage']==2
                                 for s in coff.symbols.values()))
        self.assertEqual(actual, expected)
        self.assertEqual(len(selected)-len(actual), 2)

    def test_changed_locale_member_fingerprint_is_rejected(self):
        records = list(archive_records((toolchain() / 'lib/LIBC.LIB').read_bytes()))
        mutated = [(offset, header, raw[:-1] + bytes([raw[-1] ^ 1])) if offset == 474028
                   else (offset, header, raw) for offset, header, raw in records]
        with patch('vendor_private_bss.archive_records', return_value=mutated):
            with self.assertRaisesRegex(ValueError, 'locale selection member differs'):
                selection_arguments()

    def test_selected_function_must_be_public_function_identity(self):
        members, providers, fingerprint = inputs()
        changed = dict(members)
        changed['handler.obj'] = Coff(members['handler.obj'].data)
        root = next(s for s in changed['handler.obj'].symbols.values() if s['name'] == '__callnewh')
        root['storage'] = 3
        with patch('vendor_private_bss.inputs', return_value=(changed, providers, fingerprint)):
            with self.assertRaisesRegex(ValueError, 'selection root identity'):
                selection_arguments()
