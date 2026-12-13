"""Complete unchanged archive members, authenticated bindings and linked layout."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import pefile
from matching_build import ROOT
from matching_core import Coff,sha
from windows_tracking import inventory,load_target
import vendor_file_runtime as files
import vendor_objects as vendor


class FileRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original=load_target()[1];cls.image=pefile.PE(data=cls.original)
        cls.loaded={p['source']:vendor.read_recipe(ROOT,p['source']) for p in files.PROFILES.values()}
        cls.records={}
        for p in files.PROFILES.values():
            _,_,_,symbols=cls.loaded[p['source']]
            for name,(_,rva,_) in p['functions'].items():
                cls.records[name]=dict(address=0x400000+rva,owner=p['owner'],function=True,segment=1,offset=rva-0x1000)
            for name in p['bindings']:
                addr=symbols[name];rva=addr-0x400000;section=cls.image.get_section_by_rva(rva)
                owner=files.FUNCTION_BINDINGS[name][4] if name in files.FUNCTION_BINDINGS else 'crt_stdio.obj' if name=='_errno' else 'imports.obj'
                cls.records[name]=dict(address=addr,owner=owner,function=name in files.FUNCTION_BINDINGS,
                    segment=cls.image.sections.index(section)+1,offset=rva-section.VirtualAddress)

    def verify(self,raw=None,records=None,**options):
        with patch.object(vendor,'read_recipe',side_effect=lambda root,source:self.loaded[source]):
            return files.verify_linked(ROOT,self.original,raw or self.original,
                                       self.records if records is None else records,**options)

    def test_both_raw_members_and_all_complete_functions_are_unmodified(self):
        for source,(recipe,raw,proof,symbols) in self.loaded.items():
            self.assertEqual(sha(raw),recipe['member_sha256'])
            self.assertNotIn('metadata_conversion',proof)
            self.assertEqual(set(proof['original_comparisons']),set(files.PROFILES[recipe['runtime_profile']]['functions']))
            self.assertTrue(all(p['state']=='relocation_match' for p in proof['original_comparisons'].values()))
            self.assertEqual(len(proof['external_bindings']),len(recipe['bindings']))
            self.assertTrue(all(p.get('linked_callee_code_equality_certified') is False
                                for p in proof['external_bindings'] if p['kind']=='function'))
            self.assertFalse(any(n.startswith('$') for n in symbols))
        proof=self.verify()
        self.assertEqual((proof['file_search']['code_bytes'],proof['file_search']['group_bytes'],
            proof['file_search']['padding_bytes'],proof['file_search']['highlow_sites']),(801,841,40,26))
        self.assertEqual((proof['pushback']['code_bytes'],proof['pushback']['highlow_sites']),(136,0))

    def test_partial_foreign_or_ambiguous_profile_members_are_rejected(self):
        for source,(recipe,raw,_,_) in self.loaded.items():
            for fault in ('partial','duplicate','rva','extra_binding','missing_binding','data','profile'):
                changed=deepcopy(recipe)
                if fault=='partial':changed['functions'][0]['byte_size']-=1
                elif fault=='duplicate':changed['functions'].append(deepcopy(changed['functions'][0]))
                elif fault=='rva':changed['functions'][0]['rva']+=1
                elif fault=='extra_binding':changed['bindings'].append('_invented')
                elif fault=='missing_binding':changed['bindings'].pop()
                elif fault=='data':changed['data']=[{}]
                else:changed['runtime_profile']='unknown'
                with self.subTest(source=source,fault=fault),self.assertRaises(ValueError):files.validate_object(raw,changed)

    def test_member_public_visibility_undefined_types_and_fpo_targets_are_checked(self):
        recipe,raw,_,_=self.loaded[files.PROFILES['file_search']['source']];c=Coff(raw)
        symoff=struct.unpack_from('<I',raw,8)[0]
        errno=next(i for i,s in c.symbols.items() if s['name']=='_errno')
        for fault in ('visibility','undefined_type','fpo'):
            changed=bytearray(raw)
            if fault=='visibility':changed[symoff+4*18+16]=3
            elif fault=='undefined_type':struct.pack_into('<H',changed,symoff+errno*18+14,32)
            else:
                pos=struct.unpack_from('<I',raw,20+40+24)[0];struct.pack_into('<I',changed,pos+4,errno)
            with self.subTest(fault=fault),self.assertRaises(ValueError):files.validate_object(bytes(changed),recipe)

    def test_callee_inventory_requires_exact_abi_owner_and_original_extent(self):
        rows=inventory(ROOT)
        for name,(logical,rva,_,_,_,_) in files.FUNCTION_BINDINGS.items():
            recipe=self.loaded[files.PROFILES['pushback' if name=='__getbuf' else 'file_search']['source']][0]
            for change in (dict(abi='wrong'),dict(classification='game'),dict(source_path='decomp/src/menu.c'),
                           dict(code_ranges=[]),dict(routine_sha256='0'*64)):
                modified=[dict(row,**change) if row['rva']==rva else row for row in rows]
                with self.subTest(name=name,change=change),patch.object(files,'inventory',return_value=modified),self.assertRaises(ValueError):
                    files.binding_addresses(ROOT,recipe)

    def test_wrong_global_address_import_name_or_ordinal_cannot_create_bindings(self):
        recipe=self.loaded[files.PROFILES['file_search']['source']][0]
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp);(root/'decomp').mkdir();(root/'docs').symlink_to(ROOT/'docs',target_is_directory=True)
            globals=json.loads((ROOT/'decomp/matching.json').read_text());imports=json.loads((ROOT/'decomp/imports.json').read_text())
            for fault in ('errno','iat','name','ordinal'):
                g,i=deepcopy(globals),deepcopy(imports)
                if fault=='errno':g['global_symbols']['_errno']['va']+=4
                elif fault=='iat':g['global_symbols']['__imp__FindClose@4']['va']+=4
                else:
                    entry=next(v for d in i['descriptors'] for v in d['imports'] if v['name']=='FindClose')
                    entry['name' if fault=='name' else 'ordinal']='OtherApi' if fault=='name' else 125
                (root/'decomp/matching.json').write_text(json.dumps(g));(root/'decomp/imports.json').write_text(json.dumps(i))
                with self.subTest(fault=fault),patch.object(files,'load_target',return_value=({},self.original)),patch.object(files,'inventory',return_value=inventory(ROOT)),self.assertRaises(ValueError):
                    files.binding_addresses(root,recipe)

    def test_complete_code_scoped_table_references_and_calls_are_checked(self):
        for rva in (0x6a1b0,0x6a1b0+54,0x6a1b0+288,0x6a300+276,0x6a470+120,0x734a0+38,0x734a0+133):
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(rva)]^=1
            with self.subTest(rva=hex(rva)),self.assertRaises(ValueError):self.verify(bytes(raw))

    def test_every_inter_function_padding_byte_is_checked(self):
        for start,size in ((0x6a2f1,15),(0x6a435,11),(0x6a462,14)):
            for rva in range(start,start+size):
                raw=bytearray(self.original);raw[self.image.get_offset_from_rva(rva)]^=1
                with self.subTest(rva=hex(rva)),self.assertRaisesRegex(ValueError,'padding'):self.verify(bytes(raw))

    def test_missing_duplicate_and_wrong_kind_highlow_relocations_are_rejected(self):
        entries=[e for b in self.image.DIRECTORY_ENTRY_BASERELOC for e in b.entries if 0x6a1b0<=e.rva<0x6a4f9 and e.type]
        for fault in ('missing','duplicate','kind'):
            raw=bytearray(self.original);entry=entries[1]
            value=0 if fault=='missing' else (3<<12)|(entries[0].rva&0xfff) if fault=='duplicate' else (1<<12)|(entry.rva&0xfff)
            struct.pack_into('<H',raw,entry.struct.get_file_offset(),value)
            with self.subTest(fault=fault),self.assertRaisesRegex(ValueError,'HIGHLOW'):self.verify(bytes(raw))

    def test_native_fpo_range_and_arguments_are_checked(self):
        entry=next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        from windows_debug import FPO
        index=next(i for i,r in enumerate(FPO.iter_unpack(self.original[entry.PointerToRawData:entry.PointerToRawData+entry.SizeOfData])) if r[0]==0x734a0)
        for offset in (4,12,14):
            raw=bytearray(self.original);raw[entry.PointerToRawData+16*index+offset]^=1
            with self.subTest(offset=offset),self.assertRaisesRegex(ValueError,'FPO'):self.verify(bytes(raw))

    def test_public_owners_callee_extents_and_import_placement_are_checked(self):
        for name in ('__findfirst','___timet_from_ft','_ungetc','__getbuf','___loctotime_t','_errno','__imp__FindClose@4'):
            for fault in ('missing','placement'):
                records=deepcopy(self.records)
                if fault=='missing':records.pop(name)
                elif name in files.IMPORTS:records[name]['address']+=4
                else:records[name]['owner']='foreign.obj'
                with self.subTest(name=name,fault=fault),self.assertRaises(ValueError):self.verify(records=records)

    def test_errno_initializer_and_vendor_archive_owners_are_checked(self):
        raw=bytearray(self.original);raw[self.image.get_offset_from_rva(0xbb0b0)]=1
        with self.assertRaisesRegex(ValueError,'initializer'):self.verify(bytes(raw))
        records=deepcopy(self.records)
        for p in files.PROFILES.values():
            for n in p['functions']:records[n]['owner']=p['vendor_owner']
        for n,(_,_,_,_,_,owner) in files.FUNCTION_BINDINGS.items():records[n]['owner']=owner
        records['_errno']['owner']='LIBC:crt0dat.obj'
        self.assertEqual(self.verify(records=records,vendor=True)['file_search']['functions'],4)
        with self.assertRaisesRegex(ValueError,'owner'):self.verify(records=records)


if __name__=='__main__':unittest.main()
