"""Whole integer routines, private order keys, independent callees and native gaps."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from build_directplay_imports import archive_records
from matching_build import ROOT,toolchain
from matching_core import Coff,sha
from windows_tracking import load_target
import pefile
import vendor_integer_strings as integers
import vendor_objects as vendor


class IntegerRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.recipe=json.loads((ROOT/integers.SOURCE).read_text())
        cls.raw=next(raw for off,n,raw in archive_records((toolchain()/'lib/LIBC.LIB').read_bytes())
                     if sha(raw)==cls.recipe['member_sha256'])
        cls.derived,cls.conversion=integers.order_object(cls.raw,cls.recipe['functions'])
        cls.original=load_target()[1];cls.image=pefile.PE(data=cls.original)
        cls.records={}
        for name,(_,rva,_,_) in integers.FUNCTIONS.items():
            cls.records[name]=dict(segment=1,offset=rva-0x1000,address=0x400000+rva,
                                   function=True,owner='crt_integer_strings.obj')
        for name,(_,rva,_,owner,_) in integers.CALLEES.items():
            cls.records[name]=dict(segment=1,offset=rva-0x1000,address=0x400000+rva,function=True,owner=owner)

    def test_only_two_storage_bytes_change_and_all_payloads_and_relocations_survive(self):
        a,b=Coff(self.raw),Coff(self.derived)
        self.assertEqual(a.sections,b.sections)
        self.assertEqual(len(self.raw),len(self.derived))
        self.assertEqual(sum(x!=y for x,y in zip(self.raw,self.derived)),2)
        self.assertEqual({c['symbol'] for c in self.conversion['promotions']},{'_xtoa','_x64toa@20'})
        for name in integers.FUNCTIONS:self.assertEqual(a.function(name),b.function(name))
        self.assertEqual(sum(len(b.function(n)[0]) for n in integers.FUNCTIONS),486)
        self.assertEqual([s['storage'] for s in b.symbols.values() if s['name'] in integers.FUNCTIONS],[2]*7)

    def test_partial_ambiguous_and_wrong_stdcall_declarations_fail(self):
        for fault in ('missing','duplicate','extent','rva','stdcall'):
            f=deepcopy(self.recipe['functions'])
            if fault=='missing':f.pop()
            elif fault=='duplicate':f[-1]=deepcopy(f[0])
            elif fault=='extent':f[0]['byte_size']-=1
            elif fault=='rva':f[0]['rva']+=1
            else:f[5]['coff_symbol']='_x64toa@24'
            with self.subTest(fault=fault),self.assertRaises(ValueError):integers.order_object(self.raw,f)
        with self.assertRaises(ValueError):integers.order_object(self.derived,self.recipe['functions'])

    def test_modified_fpo_target_or_private_visibility_is_rejected(self):
        c=Coff(self.raw);symoff=struct.unpack_from('<I',self.raw,8)[0]
        raw=bytearray(self.raw);raw[symoff+9*18+16]=2
        with self.assertRaises(ValueError):integers.order_object(bytes(raw),self.recipe['functions'])
        relptr=struct.unpack_from('<I',self.raw,20+40+24)[0]
        raw=bytearray(self.raw);struct.pack_into('<I',raw,relptr+4,9)
        with self.assertRaises(ValueError):integers.order_object(bytes(raw),self.recipe['functions'])

    def test_only_two_explicit_providers_are_allowed(self):
        addresses,proofs=integers.callee_addresses(ROOT,self.recipe['callees'])
        self.assertEqual(addresses,{'__aulldiv':0x472010,'__aullrem':0x472080})
        self.assertEqual(len(proofs),2)
        for callees in ([],self.recipe['callees'][:1],list(reversed(self.recipe['callees'])),
                        [dict(source=integers.SOURCE,coff_symbol='__aulldiv'),self.recipe['callees'][1]]):
            with self.subTest(callees=callees),self.assertRaises(ValueError):integers.callee_addresses(ROOT,callees)

    def test_provider_inventory_classification_abi_and_region_are_bound(self):
        rows=integers.inventory(ROOT)
        for change in (dict(classification='game'),dict(abi='wrong ABI'),dict(source_path=integers.SOURCE),
                       dict(code_ranges=[dict(rva=0x72010,byte_size=103)])):
            modified=[dict(f,**change) if f['rva']==0x72010 else f for f in rows]
            with self.subTest(change=change),patch.object(integers,'inventory',return_value=modified),self.assertRaises(ValueError):
                integers.callee_addresses(ROOT,self.recipe['callees'])

    def test_whole_original_fixture_preserves_group_callees_and_all_seven_frames(self):
        proof=integers.verify_linked(ROOT,self.original,self.original,self.records)
        self.assertEqual(proof['complete_group_bytes'],496)
        self.assertEqual(proof['inter_function_padding_bytes'],10)
        self.assertEqual(proof['independent_arithmetic_callees'],2)
        self.assertEqual(proof['arithmetic_code_bytes'],221)
        self.assertEqual(proof['original_frame_records'],7)

    def test_every_gap_byte_is_checked_even_when_all_function_bodies_match(self):
        start=self.image.get_offset_from_rva(integers.GROUP_RVA)
        for offset in (60,61,62,63,207,238,239,301,302,303):
            raw=bytearray(self.original);raw[start+offset]^=1
            with self.subTest(offset=offset),self.assertRaisesRegex(ValueError,'padding bytes differ'):
                integers.verify_linked(ROOT,self.original,bytes(raw),self.records)

    def test_callee_code_wrong_owner_missing_symbol_and_changed_call_are_rejected(self):
        for fault in ('code','owner','missing','call','order'):
            raw=bytearray(self.original);records=deepcopy(self.records)
            if fault=='code':raw[self.image.get_offset_from_rva(0x72010)]^=1
            elif fault=='owner':records['__aulldiv']['owner']='foreign.obj'
            elif fault=='missing':records.pop('__aullrem')
            elif fault=='call':raw[self.image.get_offset_from_rva(0x78980)+61]^=1
            else:records['_xtoa']['address']+=16;records['_xtoa']['offset']+=16
            with self.subTest(fault=fault),self.assertRaises(ValueError):
                integers.verify_linked(ROOT,self.original,bytes(raw),records)

    def test_vendor_private_names_are_bound_to_the_member_scope(self):
        records=deepcopy(self.records)
        for name,r in records.items():
            r['owner']='LIBC:xtoa.obj' if name in integers.FUNCTIONS else integers.CALLEES[name][4]
        def line(name,r):return f" {r['segment']:04x}:{r['offset']:08x} {name} {r['address']:08x} f {r['owner']}"
        lines=[line(name,records[name]) for name in integers.FUNCTIONS]
        publics={n:r for n,r in records.items() if n not in ('_xtoa','_x64toa@20')}
        result=integers.vendor_symbols('\n'.join(lines),publics)
        self.assertEqual(result,records)
        unrelated=line('_xtoa',dict(records['_xtoa'],owner='LIBC:unrelated.obj',address=0x400010))
        self.assertEqual(integers.vendor_symbols('\n'.join(lines+[unrelated]),publics),records)
        for text in ('\n'.join(lines[:1]+lines[2:]),'\n'.join(lines).replace('_x64toa@20','_x64toa@24'),
                     '\n'.join(lines+[line('_xtoa',dict(records['_xtoa'],address=0x401234))])):
            with self.subTest(text=text),self.assertRaises(ValueError):integers.vendor_symbols(text,publics)

    def test_changed_native_frame_argument_count_is_rejected(self):
        entry=next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        from windows_debug import FPO
        frames=self.original[entry.PointerToRawData:entry.PointerToRawData+entry.SizeOfData]
        index=next(i for i,row in enumerate(FPO.iter_unpack(frames)) if row[0]==0x78980)
        raw=bytearray(self.original);raw[entry.PointerToRawData+index*16+12]^=1
        with self.assertRaisesRegex(ValueError,'FPO'):
            integers.verify_linked(ROOT,self.original,bytes(raw),self.records)

    def test_recipe_provenance_includes_both_independently_matched_callees(self):
        recipe,member,proof,symbols=vendor.read_recipe(ROOT,integers.SOURCE)
        self.assertEqual(member,self.derived)
        self.assertEqual(proof['member_sha256'],sha(self.raw))
        self.assertEqual(proof['metadata_conversion']['derived_object_sha256'],sha(self.derived))
        self.assertEqual(set(proof['original_comparisons']),set(integers.FUNCTIONS))
        self.assertEqual(len(proof['callee_providers']),2)
        self.assertEqual(set(symbols),set((*integers.FUNCTIONS,*integers.CALLEES)))


if __name__=='__main__':unittest.main()
