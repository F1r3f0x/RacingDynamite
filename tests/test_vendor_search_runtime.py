"""Whole search members cover every logical byte without clipping native entries."""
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
import vendor_objects as vendor
import vendor_search_runtime as search


class SearchRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.loaded={p['source']:vendor.read_recipe(ROOT,p['source']) for p in search.PROFILES.values()}
        archive=list(archive_records((toolchain()/'lib/LIBC.LIB').read_bytes()))
        cls.raw={s:next(b for _,_,b in archive if sha(b)==r[0]['member_sha256']) for s,r in cls.loaded.items()}
        cls.original=load_target()[1];cls.image=pefile.PE(data=cls.original);cls.records={}
        for name,rva,owner,fn in ((search.GROUP,0x6f6a0,'crt_character_search.obj',True),
                ('_strchr',0x6f6b0,'crt_character_search.obj',False),
                (search.HELPER,0x6f6b6,'crt_character_search.obj',False),
                ('_strstr',0x69ca0,'crt_substring_search.obj',True)):
            s=cls.image.get_section_by_rva(rva)
            cls.records[name]=dict(address=0x400000+rva,owner=owner,function=fn,
                segment=cls.image.sections.index(s)+1,offset=rva-s.VirtualAddress)
        cls.rows=inventory(ROOT);cls.config=json.loads((ROOT/'decomp/matching.json').read_text())

    def verify(self,raw=None,records=None,**options):
        with patch.object(vendor,'read_recipe',side_effect=lambda root,s:self.loaded[s]):
            return search.verify_linked(ROOT,self.original,raw or self.original,
                self.records if records is None else records,**options)

    def test_all_payloads_entries_and_semantic_relocations_survive_metadata_conversion(self):
        for p in search.PROFILES.values():
            r,b,proof,_=self.loaded[p['source']];before=Coff(self.raw[p['source']]);after=Coff(b)
            self.assertEqual(after.sections,[dict(s,flags=s['flags']|0x1000 if i==0 else s['flags']) for i,s in enumerate(before.sections)])
            self.assertEqual(after.function(p['key']),(before.sections[0]['data'],before.sections[0]['relocations']))
            self.assertEqual(json.loads(json.dumps(proof)),proof)
            self.assertEqual(proof['original_comparisons'][p['key']]['state'],'relocation_match')
            for old,new in proof['metadata_conversion']['symbol_index_map'].items():
                old=int(old);expected=dict(before.symbols[old])
                if old==2:
                    aux=bytearray(expected['aux']);aux[14]=1;expected['aux']=bytes(aux)
                if p['offset'] and expected['name']=='_strchr':expected['type']=0
                self.assertEqual(after.symbols[new],expected)
            with self.assertRaises(ValueError):Coff(self.raw[p['source']]).function(p['api'])
        c=Coff(self.loaded[search.CHARACTER][1])
        self.assertEqual([(s['name'],s['value'],s['type']) for s in c.symbols.values() if s['storage']==2],
            [(search.GROUP,0,32),(search.HELPER,22,0),('_strchr',16,0)])
        with self.assertRaises(ValueError):c.function('_strchr')
        with self.assertRaises(ValueError):c.function(search.HELPER)

    def test_real_relocation_indices_move_without_site_kind_target_or_addend_changes(self):
        for source,section in ((search.SUBSTRING,0),(search.CHARACTER,2)):
            a,b=self.raw[source],self.loaded[source][1]
            at=struct.unpack_from('<I',a,20+40*section+24)[0]
            old,new=struct.unpack_from('<IIH',a,at),struct.unpack_from('<IIH',b,at)
            self.assertNotEqual(old[1],new[1]);self.assertEqual((old[0],old[2]),(new[0],new[2]))
            self.assertEqual(Coff(a).sections[section]['relocations'],Coff(b).sections[section]['relocations'])

    def test_partial_foreign_changed_or_already_converted_members_fail(self):
        for source,(r,b,_,_) in self.loaded.items():
            for fault in ('size','rva','abi','bindings','data','duplicate','profile','file','hash'):
                modified=deepcopy(r)
                if fault=='size':modified['functions'][0]['byte_size']-=1
                elif fault=='rva':modified['functions'][0]['rva']+=1
                elif fault=='abi':modified['functions'][0]['abi']='wrong'
                elif fault=='bindings':modified['bindings'].append('_foreign')
                elif fault=='data':modified['data']=[{}]
                elif fault=='duplicate':modified['functions'].append(deepcopy(modified['functions'][0]))
                elif fault=='profile':modified['runtime_profile']='foreign'
                elif fault=='file':modified['source_file']='foreign.c'
                else:modified['member_sha256']='0'*64
                with self.subTest(source=source,fault=fault),self.assertRaises(ValueError):search.order_object(self.raw[source],modified)
            with self.assertRaises(ValueError):search.order_object(b,r)
            raw=bytearray(self.raw[source]);raw[0]^=1
            with self.assertRaises(ValueError):search.order_object(bytes(raw),r)


    def test_substring_binding_requires_complete_provider_and_its_defined_private_entry(self):
        r=self.loaded[search.SUBSTRING][0]
        with patch.object(vendor,'read_recipe',return_value=self.loaded[search.CHARACTER]) as read:
            addresses,proof=search.binding_addresses(ROOT,r)
        read.assert_called_once_with(ROOT,search.CHARACTER)
        self.assertEqual(addresses,{search.HELPER:0x46f6b6});self.assertEqual(proof[0]['provider_code_bytes'],204)
        self.assertEqual(proof[0]['provider_whole_comparison']['state'],'relocation_match')
        self.assertFalse(proof[0]['inferred_from_instruction_operand'])


    def test_whole_fixture_checks_332_physical_bytes_and_native_frame_identity(self):
        p=self.verify()
        self.assertEqual((p['functions'],p['physical_code_bytes'],p['logical_inventory_bytes']),(2,332,321))
        self.assertEqual((p['shared_return_bytes'],p['internal_alignment_bytes'],p['public_entry_offset'],p['private_entry_offset']),(5,11,16,22))
        self.assertEqual((p['original_frame_records'],p['substring_original_frame_records'],p['highlow_sites']),(1,0,0))
        self.assertTrue(p['absolute_original_placement_recovered'])

    def test_shared_return_alignment_entries_body_boundaries_and_external_branch_are_compared(self):
        for p in search.PROFILES.values():
            points=(*range(23),45,86,145,202,203) if p['offset'] else (0,23,24,108,109,110,111,112,113,114,115,126,127)
            for offset in points:
                raw=bytearray(self.original);raw[self.image.get_offset_from_rva(p['rva'])+offset]^=1
                with self.subTest(profile=p['logical'],offset=offset),self.assertRaises(ValueError):self.verify(bytes(raw))

    def test_public_and_private_coordinates_owners_and_function_kinds_are_bound(self):
        for name in self.records:
            for field in ('address','offset','segment','owner','function','missing'):
                records=deepcopy(self.records)
                if field=='missing':records.pop(name)
                elif field=='owner':records[name][field]='foreign.obj'
                elif field=='function':records[name][field]=not records[name][field]
                else:records[name][field]+=1
                with self.subTest(name=name,field=field),self.assertRaises((ValueError,KeyError)):self.verify(records=records)

    def test_native_fpo_fields_and_absence_of_prefix_or_substring_frames_are_required(self):
        debug=next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        rows=list(FPO.iter_unpack(self.original[debug.PointerToRawData:debug.PointerToRawData+debug.SizeOfData]))
        i=next(i for i,r in enumerate(rows) if r[0]==0x6f6b0)
        for offset in (0,4,8,12,14):
            raw=bytearray(self.original);raw[debug.PointerToRawData+i*16+offset]^=1
            with self.subTest(offset=offset),self.assertRaisesRegex(ValueError,'FPO'):self.verify(bytes(raw))
        j=0 if i!=0 else 1
        for rva in (0x6f6a0,0x6f6a5,0x69ca0,0x69d1f):
            raw=bytearray(self.original);struct.pack_into('<I',raw,debug.PointerToRawData+j*16,rva)
            with self.subTest(phantom=hex(rva)),self.assertRaisesRegex(ValueError,'FPO'):self.verify(bytes(raw))

    def test_unexpected_raw_pe_fixups_including_pre_entry_bytes_fail(self):
        for rva in (0x6f69d,0x6f6a0,0x6f6af,0x6f6b6,0x6f76b,0x69ca0,0x69d1f):
            block=next(b for b in self.image.DIRECTORY_ENTRY_BASERELOC if b.struct.VirtualAddress==rva&~4095)
            e=block.entries[0]
            for kind in (1,3,10):
                raw=bytearray(self.original);struct.pack_into('<H',raw,e.struct.get_file_offset(),(kind<<12)|(rva&4095))
                with self.subTest(rva=hex(rva),kind=kind),self.assertRaises(ValueError):self.verify(bytes(raw))


    def test_vendor_link_uses_raw_library_entry_labels_and_both_complete_members(self):
        records=deepcopy(self.records);records.pop(search.GROUP)
        for name in ('_strchr',search.HELPER):records[name]['owner']='LIBC:strchr.obj'
        records['_strchr']['function']=True;records['_strstr']['owner']='LIBC:strstr.obj'
        self.assertEqual(self.verify(records=records,vendor=True)['whole_members_verified'],2)
        with self.assertRaises((ValueError,KeyError)):self.verify(records=records)


if __name__=='__main__':unittest.main()
