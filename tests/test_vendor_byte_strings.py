"""Whole native copy ownership preserves logical matches, aliases and frame quirks."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import pefile
from build_directplay_imports import archive_records
from matching_build import ROOT,toolchain
from matching_core import Coff,sha
from windows_debug import FPO
from windows_tracking import inventory,load_target
import code_order
import vendor_objects as vendor
import vendor_byte_strings as strings


class ByteStringRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.loaded={p['source']:vendor.read_recipe(ROOT,p['source']) for p in strings.PROFILES.values()}
        archive=list(archive_records((toolchain()/'lib/LIBC.LIB').read_bytes()))
        cls.raw={s:next(b for _,_,b in archive if sha(b)==r[0]['member_sha256']) for s,r in cls.loaded.items()}
        cls.original=load_target()[1];cls.image=pefile.PE(data=cls.original);cls.records={}
        for p in strings.PROFILES.values():
            rva=p['rva'];section=cls.image.get_section_by_rva(rva)
            cls.records[p['key']]=dict(address=0x400000+rva,owner=p['owner'],function=True,
                segment=cls.image.sections.index(section)+1,offset=rva-section.VirtualAddress)
        cls.records['_strcat']=dict(cls.records['_strcpy'],address=0x477490,
            offset=cls.records['_strcpy']['offset']+16,function=False)
        cls.rows=inventory(ROOT);cls.config=json.loads((ROOT/'decomp/matching.json').read_text())

    def verify(self,raw=None,records=None,**options):
        with patch.object(vendor,'read_recipe',side_effect=lambda root,s:self.loaded[s]):
            return strings.verify_linked(ROOT,self.original,raw or self.original,
                self.records if records is None else records,**options)

    def test_complete_payloads_native_fpo_targets_and_entry_values_survive_conversion(self):
        for p in strings.PROFILES.values():
            _,derived,proof,_=self.loaded[p['source']];before=Coff(self.raw[p['source']]);after=Coff(derived)
            self.assertEqual(after.sections,[dict(s,flags=s['flags']|0x1000 if i==0 else s['flags']) for i,s in enumerate(before.sections)])
            self.assertEqual(after.function(p['key']),(before.sections[0]['data'],[]))
            self.assertEqual(json.loads(json.dumps(proof)),proof)
            self.assertEqual(proof['original_comparisons'][p['key']]['state'],'relocation_match')
            self.assertEqual(after.sections[2]['relocations'],[(0,p['fpo_api'],7)])
            with self.assertRaises(ValueError):before.function(p['key'])
        c=Coff(self.loaded[strings.COPY][1])
        self.assertEqual([(s['name'],s['value'],s['type']) for s in c.symbols.values() if s['storage']==2],
            [('_strcpy',0,32),('_strcat',16,0)])
        self.assertEqual(len(c.function('_strcpy')[0]),240)
        with self.assertRaises(ValueError):c.function('_strcat')

    def test_only_registered_symbol_metadata_and_corresponding_indices_change(self):
        for source,(_,derived,proof,_) in self.loaded.items():
            before,after=Coff(self.raw[source]),Coff(derived)
            for i,j in proof['metadata_conversion']['symbol_index_map'].items():
                i=int(i);expected=dict(before.symbols[i])
                if i==2:
                    aux=bytearray(expected['aux']);aux[14]=1;expected['aux']=bytes(aux)
                if source==strings.COPY and i==9:expected['type']=0
                self.assertEqual(after.symbols[j],expected)
            at=struct.unpack_from('<I',self.raw[source],20+2*40+24)[0]
            old,new=struct.unpack_from('<IIH',self.raw[source],at),struct.unpack_from('<IIH',derived,at)
            self.assertEqual((old[0],old[2]),(new[0],new[2]))
            self.assertEqual(new[1],proof['metadata_conversion']['symbol_index_map'][str(old[1])])

    def test_partial_foreign_changed_or_already_converted_members_fail(self):
        for source,(r,derived,_,_) in self.loaded.items():
            for fault in ('size','rva','abi','bindings','data','duplicate','profile','file','hash'):
                m=deepcopy(r)
                if fault=='size':m['functions'][0]['byte_size']-=1
                elif fault=='rva':m['functions'][0]['rva']+=1
                elif fault=='abi':m['functions'][0]['abi']='wrong'
                elif fault=='bindings':m['bindings'].append('_foreign')
                elif fault=='data':m['data']=[{}]
                elif fault=='duplicate':m['functions'].append(deepcopy(m['functions'][0]))
                elif fault=='profile':m['runtime_profile']='foreign'
                elif fault=='file':m['source_file']='foreign.c'
                else:m['member_sha256']='0'*64
                with self.subTest(source=source,fault=fault),self.assertRaises(ValueError):strings.order_object(self.raw[source],m)
            with self.assertRaises(ValueError):strings.order_object(derived,r)
            raw=bytearray(self.raw[source]);raw[0]^=1
            with self.assertRaises(ValueError):strings.order_object(bytes(raw),r)


    def test_concat_binding_comes_from_the_defined_label_in_the_complete_provider(self):
        recipe,raw,_,_=self.loaded[strings.COPY];addresses,proof=strings.binding_addresses(recipe,Coff(raw))
        self.assertEqual(addresses,{'_strcat':0x477490});self.assertEqual(proof[0]['complete_provider_bytes'],240)
        self.assertEqual(proof[0]['defined_entry_offset'],16);self.assertFalse(proof[0]['inferred_from_instruction_operand'])
        with self.assertRaises(ValueError):strings.binding_addresses(recipe,Coff(self.raw[strings.COPY]))

    def test_whole_fixture_checks_unique_scope_shared_tail_alignment_and_native_frames(self):
        p=self.verify()
        self.assertEqual((p['functions'],p['whole_members_verified'],p['physical_code_bytes']),(4,3,654))
        self.assertEqual((p['logical_inventory_bytes'],p['unique_logical_code_bytes'],p['shared_copy_tail_bytes']),(772,645,127))
        self.assertEqual((p['shared_tail_offset'],p['concat_public_offset'],p['internal_alignment_bytes']),(113,16,9))
        self.assertEqual((p['original_frame_records'],p['copy_public_frame_records'],p['highlow_sites']),(3,0,0))
        self.assertTrue(p['absolute_original_placement_recovered'])

    def test_all_nine_alignment_bytes_both_entries_shared_tail_and_body_boundaries_are_compared(self):
        for rva,points in ((0x77480,(0,6,*range(7,16),16,21,112,113,238,239)),(0x77400,(0,26,32,122)),(0x6a850,(0,7,12,13,173,290))):
            for offset in points:
                raw=bytearray(self.original);raw[self.image.get_offset_from_rva(rva)+offset]^=1
                with self.subTest(rva=hex(rva),offset=offset),self.assertRaises(ValueError):self.verify(bytes(raw))

    def test_all_owners_and_native_concat_coordinates_are_required(self):
        for name in self.records:
            records=deepcopy(self.records);records[name]['owner']='foreign.obj'
            with self.subTest(owner=name),self.assertRaises(ValueError):self.verify(records=records)
        for field in ('address','offset','segment','function','missing'):
            records=deepcopy(self.records)
            if field=='missing':records.pop('_strcat')
            elif field=='function':records['_strcat'][field]=True
            else:records['_strcat'][field]+=1
            with self.subTest(coordinate=field),self.assertRaises((ValueError,KeyError)):self.verify(records=records)

    def test_every_native_frame_and_absence_of_a_copy_prefix_frame_are_checked(self):
        debug=next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        rows=list(FPO.iter_unpack(self.original[debug.PointerToRawData:debug.PointerToRawData+debug.SizeOfData]))
        for rva in (0x77400,0x77490,0x6a850):
            i=next(i for i,row in enumerate(rows) if row[0]==rva)
            for offset in (4,12,14):
                raw=bytearray(self.original);raw[debug.PointerToRawData+i*16+offset]^=1
                with self.subTest(rva=hex(rva),field=offset),self.assertRaisesRegex(ValueError,'FPO'):self.verify(bytes(raw))
        raw=bytearray(self.original);struct.pack_into('<I',raw,debug.PointerToRawData,0x77480)
        with self.assertRaisesRegex(ValueError,'FPO'):self.verify(bytes(raw))

    def test_raw_pe_fixups_inside_or_straddling_the_complete_groups_fail(self):
        for rva in (0x7747d,0x77480,0x77487,0x7756f,0x77420,0x6a850):
            block=next(b for b in self.image.DIRECTORY_ENTRY_BASERELOC if b.struct.VirtualAddress==rva&~4095)
            raw=bytearray(self.original);struct.pack_into('<H',raw,block.entries[0].struct.get_file_offset(),(3<<12)|(rva&4095))
            with self.subTest(rva=hex(rva)),self.assertRaisesRegex(ValueError,'HIGHLOW'):self.verify(bytes(raw))

    def test_interior_frame_owner_and_raw_vendor_aliases_are_distinct_and_strict(self):
        records=deepcopy(self.records)
        for p in strings.PROFILES.values():records[p['key']]['owner']=p['vendor_owner']
        records['_strcat']=dict(records['_strcat'],owner='LIBC:strcat.obj',function=True)
        self.assertEqual(self.verify(records=records,vendor=True)['whole_members_verified'],3)
        with self.assertRaises(ValueError):self.verify(records=records)


if __name__=='__main__':unittest.main()
