"""Adversarial byte-matching acceptance tests; no compiler needed for unit cases."""
import json
from pathlib import Path
import sqlite3
import struct
import sys
import tempfile
import unittest

import pefile
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from matching_core import Coff, compare_function, compare_image, compare_regions
from workflow import enforce
from windows_tracking import load_target, union_size
from verify_matching import address_correspondences, image_diagnostics


def coff(code=b'\xb8\x01\0\0\0\xc3', flags=0x1000|0x20, value=0):
    symoff=60+len(code)
    header=struct.pack('<HHIIIHH',0x14c,1,0,symoff,1,0,0)
    section=b'.text\0\0\0'+struct.pack('<IIIIIIHHI',0,0,len(code),60,0,0,0,0,flags)
    symbol=b'_test\0\0\0'+struct.pack('<IhHBB',value,1,0x20,2,0)
    return header+section+code+symbol+struct.pack('<I',4)


def coff_zero_fill(size, flags=0xc0400080, offset=0, relocations=0):
    header = struct.pack('<HHIIIHH', 0x14c, 1, 0, 60, 1, 0, 0)
    section = b'.bss\0\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, size, offset, 0, 0, relocations, 0, flags)
    symbol = b'_state\0\0' + struct.pack('<IhHBB', 0, 1, 0, 3, 0)
    return header + section + symbol + struct.pack('<I', 4)


class MatchingTests(unittest.TestCase):
    def test_decorated_crt_name_cannot_manufacture_normal_exit_match(self):
        functions=[dict(symbol_name='_exit',rva=0x697e0,classification='crt',source_path=None),
                   dict(symbol_name='__exit',rva=0x69800,classification='crt',source_path=None)]
        original=b'\xe8'+struct.pack('<i',0x4697e0-0x401005)+b'\xc3'
        rebuilt=b'\xe8'+b'\0'*4+b'\xc3'
        with tempfile.TemporaryDirectory() as temp:
            symbols=address_correspondences(Path(temp),{'image_base':'0x400000'},functions,{})
        result=compare_function(original,rebuilt,0x401000,[(1,'__exit',0x14)],symbols)
        self.assertEqual(result['state'],'blocked')

    def test_explicit_quick_exit_cannot_match_normal_exit(self):
        functions=[dict(symbol_name='_exit',rva=0x697e0,classification='crt',source_path=None)]
        original=b'\xe8'+struct.pack('<i',0x4697e0-0x401005)+b'\xc3'
        rebuilt=b'\xe8'+b'\0'*4+b'\xc3'
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp);(root/'evidence.md').write_text('Verified quick-exit entry at 00469800.\n')
            symbols=address_correspondences(root,{'image_base':'0x400000'},functions,
                {'__exit':{'va':0x469800,'evidence':'evidence.md'}})
        self.assertEqual(compare_function(original,rebuilt,0x401000,[(1,'__exit',0x14)],symbols)['state'],'different')

    def test_leading_underscore_source_definition_keeps_real_c_decoration(self):
        functions=[dict(symbol_name='_hook',rva=0x2000,classification='crt',source_path='decomp/src/hook.c')]
        original=b'\xe8'+struct.pack('<i',0x402000-0x401005)+b'\xc3'
        rebuilt=b'\xe8'+b'\0'*4+b'\xc3'
        with tempfile.TemporaryDirectory() as temp:
            symbols=address_correspondences(Path(temp),{'image_base':'0x400000'},functions,{})
        self.assertEqual(compare_function(original,rebuilt,0x401000,[(1,'__hook',0x14)],symbols)['state'],'relocation_match')

    def test_multirange_match(self):
        result=compare_regions([(0x401000,b'\x90'),(0x402000,b'\xc3')],[(b'\x90',[]),(b'\xc3',[])],{})
        self.assertEqual(result['state'],'relocation_match')
        self.assertEqual(result['original_size'],2)
    def test_multirange_missing_tail_rejected(self):
        with self.assertRaises(ValueError):
            compare_regions([(0x401000,b'\x90'),(0x402000,b'\xc3')],[(b'\x90',[])],{})
    def test_multirange_changed_tail_rejected(self):
        result=compare_regions([(0x401000,b'\x90'),(0x402000,b'\xc3')],[(b'\x90',[]),(b'\x90',[])],{})
        self.assertEqual(result['state'],'different')
    def test_empty_function_rejected(self):
        with self.assertRaises(ValueError):
            compare_function(b'',b'',0)
    def test_complete_equal(self):
        self.assertEqual(compare_function(b'\xc3',b'\xc3',0x401000)['state'],'relocation_match')
    def test_prefix_rejected(self):
        self.assertEqual(compare_function(b'\x90\xc3',b'\x90',0)['state'],'different')
    def test_suffix_rejected(self):
        self.assertEqual(compare_function(b'\xc3',b'\xc3\x90',0)['state'],'different')
    def test_register_change(self):
        self.assertEqual(compare_function(b'\x31\xc0\xc3',b'\x31\xc9\xc3',0)['state'],'different')
    def test_opcode_change(self):
        self.assertEqual(compare_function(b'\x40\xc3',b'\x48\xc3',0)['state'],'different')
    def test_literal_change(self):
        self.assertEqual(compare_function(b'\x6a\x01',b'\x6a\x02',0)['state'],'different')
    def test_absolute_reference(self):
        a=b'\xa1'+struct.pack('<I',0x510004)
        b=b'\xa1'+struct.pack('<I',4)
        self.assertEqual(compare_function(a,b,0x401000,[(1,'g',6)],{'g':0x510000})['state'],'relocation_match')
    def test_wrong_global(self):
        a=b'\xa1'+struct.pack('<I',0x510000)
        b=b'\xa1'+b'\0'*4
        self.assertEqual(compare_function(a,b,0x401000,[(1,'g',6)],{'g':0x520000})['state'],'different')
    def test_relative_call(self):
        a=b'\xe8'+struct.pack('<i',0x402000-0x401005)
        self.assertEqual(compare_function(a,b'\xe8'+b'\0'*4,0x401000,[(1,'f',0x14)],{'f':0x402000})['state'],'relocation_match')
    def test_wrong_callee(self):
        a=b'\xe8'+struct.pack('<i',0x402000-0x401005)
        self.assertEqual(compare_function(a,b'\xe8'+b'\0'*4,0x401000,[(1,'f',0x14)],{'f':0x402001})['state'],'different')
    def test_wrong_addend(self):
        a=struct.pack('<I',0x510000)
        self.assertEqual(compare_function(a,struct.pack('<I',1),0,[(0,'g',6)],{'g':0x510000})['state'],'different')
    def test_unresolved_reference(self):
        self.assertEqual(compare_function(b'\0'*4,b'\0'*4,0,[(0,'g',6)],{})['state'],'blocked')
    def test_unsupported_reference(self):
        self.assertEqual(compare_function(b'\0'*4,b'\0'*4,0,[(0,'g',99)],{'g':0})['state'],'blocked')
    def test_overlap_rejected(self):
        with self.assertRaises(ValueError):
            compare_function(b'\0'*5,b'\0'*5,0,[(0,'g',6),(1,'g',6)],{'g':0})
    def test_out_of_range_rejected(self):
        with self.assertRaises(ValueError):
            compare_function(b'\0'*4,b'\0'*4,0,[(1,'g',6)],{'g':0})
    def test_uninitialized_extent_has_no_stored_payload(self):
        for size in (0, 1, 2404, 0xffffffff):
            with self.subTest(size=size):
                raw = coff_zero_fill(size)
                section = Coff(raw).sections[0]
                self.assertEqual(section['size'], size)
                self.assertEqual(section['data'], b'')
                self.assertEqual(section['flags'], 0xc0400080)
                self.assertEqual(section['relocations'], [])

    def test_uninitialized_section_cannot_disguise_code(self):
        with self.assertRaisesRegex(ValueError, 'Uninitialized COFF section'):
            Coff(coff(flags=0x1000 | 0x20 | 0x80))

    def test_uninitialized_comdat_is_never_function_code(self):
        raw = bytearray(coff(flags=0x1000 | 0x80))
        struct.pack_into('<I', raw, 40, 0)
        parsed = Coff(raw)
        self.assertEqual(parsed.sections[0]['data'], b'')
        with self.assertRaisesRegex(ValueError, 'not an isolated code COMDAT'):
            parsed.function('_test')

    def test_uninitialized_section_cannot_claim_initialized_data(self):
        with self.assertRaisesRegex(ValueError, 'Uninitialized COFF section'):
            Coff(coff_zero_fill(4, flags=0x80 | 0x40))

    def test_uninitialized_section_cannot_have_file_payload(self):
        for offset in (1, 60):
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'Uninitialized COFF section'):
                Coff(coff_zero_fill(4, offset=offset))

    def test_uninitialized_relocations_fail_closed(self):
        with self.assertRaisesRegex(ValueError, 'Uninitialized COFF section relocations'):
            Coff(coff_zero_fill(4, relocations=1))

    def test_initialized_payload_cannot_read_coff_headers(self):
        for flags in (0x1000 | 0x20, 0x40):
            for offset in (0, 1, 59):
                raw = bytearray(coff(flags=flags))
                struct.pack_into('<I', raw, 40, offset)
                with self.subTest(flags=flags, offset=offset), self.assertRaisesRegex(ValueError, 'overlaps headers'):
                    Coff(raw)

    def test_material_proof_binds_uninitialized_extent(self):
        from build_directinput_imports import material
        first, second = Coff(coff_zero_fill(4)), Coff(coff_zero_fill(8))
        self.assertEqual(first.sections[0]['data'], second.sections[0]['data'])
        self.assertNotEqual(material(first), material(second))

    def test_coff_full_section(self):
        self.assertEqual(Coff(coff()).function('_test')[0],b'\xb8\x01\0\0\0\xc3')
        self.assertEqual(Coff(coff()).sections[0]['size'], 6)
    def test_non_comdat_rejected(self):
        with self.assertRaises(ValueError):
            Coff(coff(flags=0x20)).function('_test')
    def test_nonzero_offset_rejected(self):
        with self.assertRaises(ValueError):
            Coff(coff(value=1)).function('_test')
    def test_truncated_object(self):
        for length in (0,10,30,59,65):
            with self.assertRaises(ValueError):
                Coff(coff()[:length])
    def test_missing_symbol(self):
        with self.assertRaises(ValueError):
            Coff(coff()).function('_other')
    def test_image_whole_file(self):
        equal = compare_image(b'abc', b'abc')
        self.assertEqual(equal['state'], 'exact_image')
        self.assertIsNone(equal['first_difference'])
        for other, offset in ((b'ab', 2), (b'abcd', 3), (b'abD', 2), (b'aDc', 1)):
            result = compare_image(b'abc', other)
            self.assertEqual(result['state'], 'different')
            self.assertEqual(result['first_difference'], offset)
            self.assertEqual(result['differing_bytes'], 1)

    def test_pe_diagnostics_compare_moved_sections_by_name(self):
        _, original = load_target()
        image = pefile.PE(data=original, fast_load=True)
        section = image.sections[0]
        contents = section.get_data()
        candidate = bytearray(original + contents)
        struct.pack_into('<I', candidate, section.get_field_absolute_offset('PointerToRawData'), len(original))
        candidate[len(original) + 2] ^= 1

        report = image_diagnostics(original, bytes(candidate))
        self.assertEqual(report['state'], 'different')
        row, *other_rows = report['pe_sections']
        self.assertEqual(row['rebuilt']['file_offset'], len(original))
        self.assertNotEqual(row['original']['file_offset'], row['rebuilt']['file_offset'])
        self.assertEqual(row['rebuilt']['rva'], row['original']['rva'])
        self.assertEqual((row['differing_bytes'], row['first_difference']), (1, 2))
        self.assertTrue(all(other['differing_bytes'] == 0 for other in other_rows))

    def test_pe_diagnostics_identify_changed_header_and_directory_fields(self):
        _, original = load_target()
        image = pefile.PE(data=original, fast_load=True)
        header = image.OPTIONAL_HEADER
        directory = next(entry for entry in header.DATA_DIRECTORY
                         if entry.name == 'IMAGE_DIRECTORY_ENTRY_BASERELOC')
        candidate = bytearray(original)
        fields = (
            ('optional.SizeOfCode', header, 'SizeOfCode'),
            ('IMAGE_DIRECTORY_ENTRY_BASERELOC.Size', directory, 'Size'),
        )
        changes = []
        for name, structure, field in fields:
            offset = structure.get_field_absolute_offset(field)
            value = getattr(structure, field)
            struct.pack_into('<I', candidate, offset, value - 1)
            changes.append(dict(field=name, original=dict(value=value, file_offset=offset),
                                rebuilt=dict(value=value - 1, file_offset=offset)))

        report = image_diagnostics(original, bytes(candidate))
        self.assertEqual(report['state'], 'different')
        self.assertEqual(report['first_difference'], changes[0]['original']['file_offset'])
        self.assertEqual(report['pe_header_differences'], changes)
        self.assertTrue(all(row['differing_bytes'] == 0 for row in report['pe_sections']))

    def test_pe_diagnostics_keep_whole_file_results_for_non_pe_inputs(self):
        report = image_diagnostics(b'abc', b'abcd')
        self.assertEqual(report['state'], 'different')
        self.assertEqual(report['first_difference'], 3)
        self.assertIn('pe_section_error', report)
        self.assertNotIn('pe_sections', report)
    def test_shared_tail_count_once(self):
        self.assertEqual(union_size([(10,10),(15,10),(40,2)]),17)
    def test_regression_rejected(self):
        for state in ('different','blocked','unreviewed'):
            with self.assertRaises(ValueError):
                enforce({'functions':[{'rva':10,'state':state}]},{10})
    def test_disappearing_match_rejected(self):
        with self.assertRaises(ValueError):
            enforce({'functions':[]},{10})
    def test_partial_progress_allowed(self):
        enforce({'functions':[{'rva':10,'state':'blocked'}]},set())
    def test_preserved_match_allowed(self):
        enforce({'functions':[{'rva':10,'state':'relocation_match'}]},{10})

if __name__=='__main__':
    unittest.main()
