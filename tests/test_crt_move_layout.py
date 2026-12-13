import sys
import struct
import unittest
from pathlib import Path

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from crt_move_layout import image_parts, verify_paths, verify_object, verify_linked, order_object, local_addresses, START, SIZE, TABLES
from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff, sha
from windows_tracking import load_target


class MoveLayoutTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original = load_target()[1]
        cls.image = pefile.PE(data=cls.original)
        cls.parts = image_parts(cls.image, START, SIZE, TABLES)
        cls.member = next(raw for offset, name, raw in archive_records((toolchain()/'lib/LIBC.LIB').read_bytes())
                          if sha(raw) == '465bdbae9c7f23bd880801bc981e27e04475d1b9953757e351cbcff7c9c787d0')
        cls.derived, cls.conversion = order_object(cls.member)
        cls.symbols = {'_memmove': dict(address=START, owner='crt_memory_move.obj', function=True)}

    def test_all_original_dispatch_paths(self):
        report = verify_paths(self.parts, self.parts)
        self.assertEqual(report['return_instructions'], 8)
        self.assertEqual(report['indexed_branches'], 4)
        self.assertEqual(report['tail_pointers'], 8)

    def test_rejects_exchanged_tail_destinations(self):
        body, sites, tables = self.parts
        tables = tables.copy()
        name = 'TrailingVecs_copydown'
        first, second, third, fourth = tables[name]
        tables[name] = (second, first, third, fourth)
        with self.assertRaises(ValueError):
            verify_paths(self.parts, (body, sites, tables))

    def test_rejects_missing_pointer_and_changed_direction(self):
        body, sites, tables = self.parts
        incomplete = sites.copy()
        incomplete.pop(next(iter(incomplete)))
        with self.assertRaisesRegex(ValueError, 'Unbound'):
            verify_paths(self.parts, (body, incomplete, tables))
        pos = 0x471e9c - START
        self.assertEqual(body[pos], 0xfd)
        with self.assertRaisesRegex(ValueError, 'instruction differs'):
            verify_paths(self.parts, (body[:pos] + bytes([0xfc]) + body[pos+1:], sites, tables))


    def test_whole_member_metadata_preserves_every_payload_symbol_and_reference(self):
        before, after = Coff(self.member), Coff(self.derived)
        with self.assertRaises(ValueError): before.function('_memmove')
        self.assertEqual(len(self.derived), len(self.member))
        self.assertEqual([s['data'] for s in before.sections], [s['data'] for s in after.sections])
        self.assertEqual([s['relocations'] for s in before.sections], [s['relocations'] for s in after.sections])
        self.assertEqual({s['name']:s for s in before.symbols.values() if s['name']!='.text'},
                         {s['name']:s for s in after.symbols.values() if s['name']!='.text'})
        self.assertEqual(local_addresses(before,START),local_addresses(after,START))
        self.assertEqual(after.symbols[4]['name'],'_memmove')
        self.assertEqual(after.sections[0]['flags'] ^ before.sections[0]['flags'],0x1000)
        self.assertEqual(len(self.conversion['relocation_index_rewrites']),4)
        proof=verify_object(after,self.original)
        self.assertEqual(proof['complete_region_comparison']['state'],'relocation_match')
        self.assertEqual(proof['reachable_instructions'],125)
        self.assertEqual(proof['dir32_relocations'],12)

    def test_changed_instruction_inline_pointer_and_alignment_bytes_are_rejected(self):
        start=struct.unpack_from('<I',self.derived,40)[0]
        for offset in (0,24,55,56,71,105,156,208,246,278,333):
            raw=bytearray(self.derived);raw[start+offset]^=1
            with self.subTest(offset=offset),self.assertRaises(ValueError):
                verify_object(Coff(bytes(raw)),self.original)

    def test_every_changed_internal_reference_and_unsupported_kind_is_rejected(self):
        relptr=struct.unpack_from('<I',self.derived,44)[0]
        for index in range(12):
            raw=bytearray(self.derived);record=relptr+index*10
            old=struct.unpack_from('<I',raw,record+4)[0]
            struct.pack_into('<I',raw,record+4,10 if old!=10 else 11)
            with self.subTest(index=index),self.assertRaises(ValueError):
                verify_object(Coff(bytes(raw)),self.original)
        raw=bytearray(self.derived);struct.pack_into('<H',raw,relptr+8,20)
        with self.assertRaises(ValueError):verify_object(Coff(bytes(raw)),self.original)

    def test_partial_members_wrong_entry_offsets_and_local_definitions_are_rejected(self):
        symoff=struct.unpack_from('<I',self.member,8)[0]
        for fault in ('size','entry','local','extra_data','selection','lines'):
            raw=bytearray(self.member)
            if fault=='size':struct.pack_into('<I',raw,36,333)
            elif fault=='entry':struct.pack_into('<I',raw,symoff+8*18+8,1)
            elif fault=='local':struct.pack_into('<I',raw,symoff+6*18+8,57)
            elif fault=='extra_data':struct.pack_into('<I',raw,76,4)
            elif fault=='selection':raw[symoff+3*18+14]=1
            else:struct.pack_into('<H',raw,54,1)
            with self.subTest(fault=fault),self.assertRaises(ValueError):order_object(bytes(raw))

    def test_linked_inline_tables_full_region_and_owner_are_required(self):
        proof=verify_linked(self.original,self.original,self.symbols,SIZE)
        self.assertEqual(proof['complete_region_bytes'],334)
        self.assertEqual(proof['inline_table_bytes'],32)
        self.assertEqual(proof['highlow_relocations'],12)
        with self.assertRaises(ValueError):verify_linked(self.original,self.original,self.symbols,333)
        with self.assertRaises(ValueError):
            verify_linked(self.original,self.original,self.symbols,SIZE,helper_owner='LIBC:memmove.obj')
        start=self.image.get_offset_from_rva(START-0x400000)
        for offset in (55,56,105,208,278):
            raw=bytearray(self.original);raw[start+offset]^=1
            with self.subTest(offset=offset),self.assertRaises(ValueError):
                verify_linked(self.original,bytes(raw),self.symbols,SIZE)

    def test_linked_missing_highlow_site_is_rejected(self):
        entry=next(e for block in self.image.DIRECTORY_ENTRY_BASERELOC for e in block.entries
                   if e.rva==START-0x400000+51)
        raw=bytearray(self.original);struct.pack_into('<H',raw,entry.struct.get_file_offset(),0)
        with self.assertRaises(ValueError):verify_linked(self.original,bytes(raw),self.symbols,SIZE)
