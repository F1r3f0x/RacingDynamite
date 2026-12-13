"""Whole allocator code/state ownership, native frames and strict relocations."""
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
from build_directplay_imports import archive_records
from matching_build import ROOT,toolchain
from matching_core import Coff,sha
from windows_debug import FPO
from windows_tracking import load_target
import vendor_small_block as allocator
import vendor_objects as vendor


class SmallBlockRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.loaded=vendor.read_recipe(ROOT,allocator.SOURCE);cls.recipe,cls.derived,cls.proof,cls.original_symbols=cls.loaded
        cls.raw=next(raw for _,_,raw in archive_records((toolchain()/'lib/LIBC.LIB').read_bytes()) if sha(raw)==cls.recipe['member_sha256'])
        cls.original=load_target()[1];cls.image=pefile.PE(data=cls.original);cls.records={}
        def put(name,va,owner,fn=False):
            s=cls.image.get_section_by_rva(va-0x400000);cls.records[name]=dict(address=va,owner=owner,function=fn,segment=cls.image.sections.index(s)+1,offset=va-0x400000-s.VirtualAddress)
        for n,(_,rva,_,_) in allocator.FUNCTIONS.items():put(n,0x400000+rva,allocator.OWNER,True)
        for a in allocator.ALIASES:put(a['coff_symbol'],0x400000+allocator.FUNCTIONS[a['target']][1],allocator.OWNER)
        for n,(alias,offset,_) in allocator.DATA.items():
            put(n,0x4bb408+offset,allocator.OWNER);put(alias,0x4bb408+offset,allocator.OWNER)
        for n in allocator.BINDINGS:
            alias=allocator.HEAP if n=='__crtheap' else n
            put(alias,cls.original_symbols[n],allocator.CHECKPOINT_HEAP_OWNER if n=='__crtheap' else 'kernel32.dll')

    def verify(self,raw=None,records=None,**options):
        with patch.object(vendor,'read_recipe',return_value=self.loaded):
            return allocator.verify_linked(ROOT,self.original,raw or self.original,self.records if records is None else records,**options)

    def test_conversion_retains_every_payload_index_and_original_definition(self):
        before,after=Coff(self.raw),Coff(self.derived)
        self.assertEqual(after.sections,[dict(s,relocations=[(at,allocator.HEAP if n=='__crtheap' else n,k) for at,n,k in s['relocations']]) for s in before.sections])
        for i,s in before.symbols.items():
            name='.RTEXT$Y0' if i==2 else allocator.HEAP if s['name']=='__crtheap' else s['name']
            self.assertEqual(after.symbols[i],dict(s,name=name))
        added=[s for i,s in after.symbols.items() if i not in before.symbols]
        self.assertEqual(len(added),6);self.assertTrue(all(s['type']==0 and s['storage']==2 for s in added))
        for a in allocator.ALIASES:
            with self.assertRaises(ValueError):after.function(a['coff_symbol'])
        self.assertEqual(len(self.proof['original_comparisons']),11)
        self.assertTrue(all(p['state']=='relocation_match' for p in self.proof['original_comparisons'].values()))

    def test_whole_state_has_only_semantic_self_links_sentinels_and_threshold(self):
        data=allocator.initializer(0x4bb408)
        self.assertEqual(len(data),2080)
        for at in (0,4,0x814):self.assertEqual(struct.unpack_from('<I',data,at)[0],0x4bb408)
        self.assertEqual(data[0x10],255);self.assertEqual(data[0x410],255)
        self.assertEqual(struct.unpack_from('<II',data,0x818),(0,480))
        self.assertEqual(data,self.image.get_data(0xbb408,2080))

    def test_partial_foreign_or_changed_recipe_fails(self):
        for fault in ('size','rva','abi','missing','duplicate','bindings','alias','state'):
            r=deepcopy(self.recipe)
            if fault=='size':r['functions'][-1]['byte_size']-=1
            elif fault=='rva':r['functions'][-1]['rva']+=1
            elif fault=='abi':r['functions'][0]['abi']='wrong'
            elif fault=='missing':r['functions'].pop()
            elif fault=='duplicate':r['functions'][-1]=deepcopy(r['functions'][0])
            elif fault=='bindings':r['bindings'].reverse()
            elif fault=='alias':r['code_aliases'][0]['target']='foreign'
            else:r['data'][0]['threshold']['value']=496
            with self.subTest(fault=fault),self.assertRaises(ValueError):allocator.order_object(self.raw,r)

    def test_raw_state_relocations_and_external_types_are_not_rewritten(self):
        c=Coff(self.raw);symoff=struct.unpack_from('<I',self.raw,8)[0]
        for fault in ('state','self_link','external_type','frame'):
            raw=bytearray(self.raw)
            if fault=='state':raw[struct.unpack_from('<I',raw,40)[0]+0x10]^=1
            elif fault=='self_link':struct.pack_into('<H',raw,struct.unpack_from('<I',raw,44)[0]+8,20)
            elif fault=='external_type':struct.pack_into('<H',raw,symoff+22*18+14,32)
            else:struct.pack_into('<I',raw,struct.unpack_from('<I',raw,20+2*40+24)[0]+4,15)
            with self.subTest(fault=fault),self.assertRaises(ValueError):allocator.order_object(bytes(raw),self.recipe)

    def test_authored_data_and_import_correspondences_are_required(self):
        for name in ('_g_crtSbhHead','_g_crtSbhCurrentRegion','_g_crtSbhEmptyPages','_g_crtSmallBlockThreshold','__imp__VirtualAlloc@16'):
            config=json.loads((ROOT/'decomp/matching.json').read_text());config['global_symbols'][name]['va']+=4
            with tempfile.TemporaryDirectory() as temp:
                root=Path(temp);(root/'decomp').mkdir();(root/'docs').symlink_to(ROOT/'docs',target_is_directory=True)
                (root/'decomp/matching.json').write_text(json.dumps(config));(root/'decomp/imports.json').write_bytes((ROOT/'decomp/imports.json').read_bytes())
                with self.subTest(name=name),patch.object(allocator,'load_target',return_value=({},self.original)),patch('matching_build.toolchain',return_value=toolchain()),self.assertRaises(ValueError):
                    if name.startswith('__imp'):allocator.binding_addresses(root,self.recipe)
                    else:allocator.data_addresses(root,self.recipe,Coff(self.derived))

    def test_complete_fixture_checks_all_bodies_padding_frames_and_state(self):
        p=self.verify()
        self.assertEqual((p['functions'],p['code_bytes'],p['group_bytes'],p['padding_bytes']),(11,2540,2604,64))
        self.assertEqual((p['original_frame_records'],p['code_highlow_sites'],p['data_highlow_sites'],p['initialized_bytes']),(11,48,3,2080))

    def test_every_body_and_each_alignment_byte_are_checked(self):
        owned=set()
        for _,rva,size,_ in allocator.FUNCTIONS.values():
            owned.update(range(rva,rva+size));raw=bytearray(self.original);raw[self.image.get_offset_from_rva(rva)]^=1
            with self.subTest(body=hex(rva)),self.assertRaises(ValueError):self.verify(bytes(raw))
        padding=set(range(allocator.GROUP_RVA,allocator.GROUP_RVA+allocator.GROUP_SIZE))-owned
        self.assertEqual(len(padding),64)
        for at in padding:
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(at)]^=1
            with self.subTest(padding=hex(at)),self.assertRaisesRegex(ValueError,'padding'):self.verify(bytes(raw))

    def test_whole_state_and_aliases_cannot_move_or_change_owner(self):
        for at in (0xbb408,0xbb40c,0xbb418,0xbb818,0xbbc1c,0xbbc20,0xbbc24):
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(at)]^=1
            with self.subTest(state=hex(at)),self.assertRaises(ValueError):self.verify(bytes(raw))
        for n in ('_Crt_GetSmallBlockThreshold','_Crt_SetSmallBlockThreshold','_g_crtSbhCurrentRegion','___small_block_heap','___sbh_threshold','___sbh_heap_check',allocator.HEAP):
            records=deepcopy(self.records);records[n]['owner']='foreign.obj'
            with self.subTest(name=n),self.assertRaises(ValueError):self.verify(records=records)
        records=deepcopy(self.records);records['__imp__HeapAlloc@12']['address']+=4
        with self.assertRaisesRegex(ValueError,'IAT'):self.verify(records=records)
        records=deepcopy(self.records);records[allocator.HEAP]['owner']='crt_heap.obj'
        with self.assertRaises(ValueError):self.verify(records=records)

    def test_raw_highlow_missing_kind_and_duplicates_fail_in_code_and_state(self):
        for start,size in ((allocator.GROUP_RVA,allocator.GROUP_SIZE),(0xbb408,2080)):
            entries=[e for b in self.image.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type and start<=e.rva<start+size]
            for fault in ('missing','kind','duplicate'):
                raw=bytearray(self.original);entry=entries[1]
                value=0 if fault=='missing' else (1<<12)|(entry.rva&0xfff) if fault=='kind' else (3<<12)|(entries[0].rva&0xfff)
                struct.pack_into('<H',raw,entry.struct.get_file_offset(),value)
                with self.subTest(start=hex(start),fault=fault),self.assertRaises(ValueError):self.verify(bytes(raw))

    def test_public_state_coordinates_are_independently_checked(self):
        for name in ('___small_block_heap','___sbh_threshold','_g_crtSbhCurrentRegion'):
            for field in ('segment','offset'):
                records=deepcopy(self.records);records[name][field]+=1
                with self.subTest(name=name,field=field),self.assertRaisesRegex(ValueError,'segment or offset'):self.verify(records=records)

    def test_all_native_frame_rows_are_required(self):
        entry=next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        frames=list(FPO.iter_unpack(self.original[entry.PointerToRawData:entry.PointerToRawData+entry.SizeOfData]))
        for _,rva,_,_ in allocator.FUNCTIONS.values():
            i=next(i for i,r in enumerate(frames) if r[0]==rva);raw=bytearray(self.original);raw[entry.PointerToRawData+16*i+12]^=1
            with self.subTest(rva=hex(rva)),self.assertRaisesRegex(ValueError,'FPO'):self.verify(bytes(raw))

    def test_vendor_needs_native_public_anchors_and_common_heap_only(self):
        records={n:dict(self.records[n],owner='LIBC:sbheap.obj') for n in allocator.FUNCTIONS}
        for n,(_,_,storage) in allocator.DATA.items():
            if storage==2:records[n]=dict(self.records[n],owner='LIBC:sbheap.obj')
        for n in allocator.BINDINGS:
            records[n]=dict(self.records[allocator.HEAP if n=='__crtheap' else n])
            if n=='__crtheap':records[n]['owner']='<common>'
        p=self.verify(records=records,vendor=True)
        self.assertEqual((p['public_field_labels'],p['legacy_api_labels']),(0,0))
        records['___sbh_threshold']['address']+=4
        with self.assertRaises(ValueError):self.verify(records=records,vendor=True)


if __name__=='__main__':unittest.main()
