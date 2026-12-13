"""Whole formatter provenance, packed lookup, private keys and raw PE fixups."""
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
from windows_tracking import inventory,load_target
import vendor_objects as vendor
import vendor_output_runtime as output


class OutputRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.loaded=vendor.read_recipe(ROOT,output.SOURCE);cls.recipe,cls.derived,cls.proof,cls.bindings=cls.loaded
        cls.raw=next(b for _,_,b in archive_records((toolchain()/'lib/LIBC.LIB').read_bytes()) if sha(b)==output.MEMBER_SHA)
        cls.coff=Coff(cls.derived);cls.original=load_target()[1];cls.image=pefile.PE(data=cls.original);cls.records={}
        def put(name,va,owner,fn=False):
            s=cls.image.get_section_by_rva(va-0x400000)
            cls.records[name]=dict(address=va,owner=owner,function=fn,segment=cls.image.sections.index(s)+1,offset=va-0x400000-s.VirtualAddress)
        for n,(_,rva,_,_) in output.FUNCTIONS.items():put(n,0x400000+rva,output.OWNER,True)
        for n,(alias,va,_,_) in output.fields(cls.coff).items():put(n,va,output.OWNER);put(alias,va,output.OWNER)
        for n,(_,rva,_,_,_,owner,_) in output.CALLEES.items():put(n,0x400000+rva,owner,True)
        for _,(alias,va,owner,_) in output.GLOBALS.items():put(alias,va,owner)
        put('_Crt_UninitializedFloatingEntry',0x471530,'crt_float_format.obj',True)

    def verify(self,raw=None,records=None,**options):
        with patch.object(vendor,'read_recipe',return_value=self.loaded):
            return output.verify_linked(ROOT,self.original,raw or self.original,self.records if records is None else records,**options)

    def changed(self,rva):
        raw=bytearray(self.original);raw[self.image.get_offset_from_rva(rva)]^=1;return bytes(raw)

    def test_metadata_only_conversion_retains_all_original_indices_and_sections(self):
        before,after=Coff(self.raw),self.coff
        self.assertEqual(after.sections,[dict(s,relocations=[(at,output.EXTERNAL_ALIASES.get(n,n),k) for at,n,k in s['relocations']]) for s in before.sections])
        for i,s in before.symbols.items():
            expected=dict(s,name='.RTEXT$Y3' if i==11 else output.EXTERNAL_ALIASES.get(s['name'],s['name']))
            if s['name'] in output.FUNCTIONS:expected['storage']=2
            self.assertEqual(after.symbols[i],expected)
        added=[s for i,s in after.symbols.items() if i not in before.symbols]
        self.assertEqual(len(added),5);self.assertTrue(all(s['type']==0 and s['storage']==2 for s in added))
        self.assertEqual(json.loads(json.dumps(self.proof)),self.proof)
        self.assertEqual(len(self.proof['original_comparisons']),7)
        self.assertTrue(all(p['state']=='relocation_match' for p in self.proof['original_comparisons'].values()))

    def test_semantic_lookup_and_null_initializers_agree_with_every_original_byte(self):
        state=self.recipe['data'][2];lookup=output.lookup(state)
        self.assertEqual(len(lookup),89);self.assertEqual(lookup,self.image.get_data(0x7b058,89))
        for classification,text in enumerate(state['character_classes'].values(),1):
            for char in text:self.assertEqual(lookup[ord(char)-32]&15,classification)
        for i,row in enumerate(state['state_transitions']):
            self.assertEqual([b>>4 for b in lookup[i*8:i*8+8]],row)
        self.assertEqual([b>>4 for b in lookup[72:]],[0]*17)
        self.assertEqual(self.coff.sections[:4],output.payloads(self.coff))

    def test_partial_foreign_or_changed_whole_recipe_fails(self):
        for fault in ('size','rva','abi','missing','duplicate','bindings','transition','class','text','pointer'):
            r=deepcopy(self.recipe)
            if fault=='size':r['functions'][0]['byte_size']-=1
            elif fault=='rva':r['functions'][0]['rva']+=1
            elif fault=='abi':r['functions'][0]['abi']='wrong'
            elif fault=='missing':r['functions'].pop()
            elif fault=='duplicate':r['functions'][-1]=deepcopy(r['functions'][0])
            elif fault=='bindings':r['bindings'].reverse()
            elif fault=='transition':r['data'][2]['state_transitions'][1][0]=0
            elif fault=='class':r['data'][2]['character_classes']['size']='h'
            elif fault=='text':r['data'][0]['text']='NULL'
            else:r['data'][3]['targets'].reverse()
            with self.subTest(fault=fault),self.assertRaises(ValueError):output.order_object(self.raw,r)
        raw=bytearray(self.raw);raw[0]^=1
        with self.assertRaises(ValueError):output.order_object(bytes(raw),self.recipe)

    def test_callee_identity_requires_authored_whole_region_abi_owner_and_hash(self):
        rows=inventory(ROOT)
        for name in ('_wctomb','__flsbuf','__aulldiv','__aullrem'):
            rva=output.CALLEES[name][1]
            for change in (dict(source_path=output.SOURCE),dict(abi='wrong'),dict(classification='game'),dict(code_ranges=[]),dict(routine_sha256='0'*64)):
                modified=[dict(f,**change) if f['rva']==rva else f for f in rows]
                with self.subTest(name=name,change=change),patch.object(output,'inventory',return_value=modified),self.assertRaises(ValueError):output.binding_addresses(ROOT,self.recipe)

    def test_data_addresses_require_all_existing_authoritative_correspondences(self):
        for _,(alias,_,_,_) in output.fields(self.coff).items():
            config=json.loads((ROOT/'decomp/matching.json').read_text());config['global_symbols'][alias]['va']+=4
            with tempfile.TemporaryDirectory() as temp:
                root=Path(temp);(root/'decomp').mkdir();(root/'docs').symlink_to(ROOT/'docs',target_is_directory=True)
                (root/'decomp/matching.json').write_text(json.dumps(config))
                with self.subTest(alias=alias),patch.object(output,'load_target',return_value=({},self.original)),self.assertRaises(ValueError):output.data_addresses(root,self.recipe,self.coff)

    def test_whole_fixture_checks_code_tables_state_frames_and_both_padding_groups(self):
        p=self.verify()
        self.assertEqual((p['functions'],p['code_bytes'],p['group_bytes'],p['padding_bytes']),(7,2687,2752,65))
        self.assertEqual((p['original_frame_records'],p['code_highlow_sites'],p['data_highlow_sites']),(7,52,2))
        self.assertEqual((p['initialized_bytes'],p['readonly_group_bytes'],p['readonly_padding_bytes'],p['packed_lookup_bytes']),(118,113,3,89))
        self.assertEqual((p['shared_locale_bytes'],p['shared_callback_slots']),(529,6));self.assertFalse(p['transitive_callee_code_equality_certified'])

    def test_each_body_embedded_table_and_all_code_gap_boundaries_are_compared(self):
        points=set();end=output.GROUP_RVA
        for _,rva,size,_ in output.FUNCTIONS.values():
            points.add(rva)
            if rva>end:points.update((end,rva-1))
            end=rva+size
        labels=self.coff.code_labels('__output',0)
        sites=[at for at,name,kind in self.coff.function('__output')[1] if name in labels and kind==6]
        points.update(output.GROUP_RVA+sites[i] for i in (0,len(sites)//2,-1))
        for at in sorted(points):
            with self.subTest(rva=hex(at)),self.assertRaises(ValueError):self.verify(self.changed(at))

    def test_complete_readonly_data_alignment_and_both_pointer_initializers_are_compared(self):
        for at in (0x7b040,0x7b04d,0x7b04e,0x7b04f,0x7b050,0x7b057,0x7b058,0x7b080,0x7b0b0,0xbbc4c,0xbbc50):
            with self.subTest(rva=hex(at)),self.assertRaises(ValueError):self.verify(self.changed(at))

    def test_shared_locale_callbacks_owners_and_label_coordinates_are_not_inferred(self):
        for at in (0xbc378,0xbc382,0xbc588,0xbbc28,0xbbc3c):
            with self.subTest(state=hex(at)),self.assertRaises(ValueError):self.verify(self.changed(at))
        for n in ('__output','_write_char','_wctomb','__flsbuf','_g_crtFloatingMain','_g_crtCharacterClass','_g_crtFormatNullText'):
            records=deepcopy(self.records);records[n]['owner']='foreign.obj'
            with self.subTest(owner=n),self.assertRaises(ValueError):self.verify(records=records)
        for field in ('segment','offset','address'):
            records=deepcopy(self.records);records['_g_crtFormatWideNullString'][field]+=4
            with self.subTest(coordinate=field),self.assertRaises(ValueError):self.verify(records=records)

    def test_raw_highlow_duplicates_missing_sites_and_wrong_kinds_fail(self):
        for start,size in ((output.GROUP_RVA,output.GROUP_SIZE),(0xbbc4c,8),(0xbbc28,24)):
            entries=[e for b in self.image.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type and start<=e.rva<start+size]
            for fault in ('missing','kind','duplicate'):
                raw=bytearray(self.original);entry=entries[1]
                value=0 if fault=='missing' else (1<<12)|(entry.rva&0xfff) if fault=='kind' else (3<<12)|(entries[0].rva&0xfff)
                struct.pack_into('<H',raw,entry.struct.get_file_offset(),value)
                with self.subTest(start=hex(start),fault=fault),self.assertRaises(ValueError):self.verify(bytes(raw))

    def test_every_native_frame_is_checked(self):
        entry=next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        frames=list(FPO.iter_unpack(self.original[entry.PointerToRawData:entry.PointerToRawData+entry.SizeOfData]))
        for _,rva,_,_ in output.FUNCTIONS.values():
            i=next(i for i,r in enumerate(frames) if r[0]==rva);raw=bytearray(self.original);raw[entry.PointerToRawData+16*i+12]^=1
            with self.subTest(rva=hex(rva)),self.assertRaisesRegex(ValueError,'FPO'):self.verify(bytes(raw))

    def test_vendor_private_functions_require_unique_whole_member_scope(self):
        records={'__output':dict(self.records['__output'],owner='LIBC:output.obj')};lines=[]
        for n in list(output.FUNCTIONS)[1:]:
            r=dict(self.records[n],owner='LIBC:output.obj')
            lines.append(f" {r['segment']:04x}:{r['offset']:08x} {n} {r['address']:08x} f {r['owner']}")
        for n in output.fields(self.coff):records[n]=dict(self.records[n],owner='LIBC:output.obj')
        for n,(_,_,_,_,_,_,owner) in output.CALLEES.items():records[n]=dict(self.records[n],owner=owner)
        for n,(alias,_,_,owner) in output.GLOBALS.items():records[n]=dict(self.records[alias],owner=owner)
        records['__fptrap']=dict(self.records['_Crt_UninitializedFloatingEntry'],owner='LIBC:crt0fp.obj')
        text='\n'.join(lines);p=self.verify(records=records,vendor_map=text);self.assertEqual(p['public_data_labels'],0)
        for bad in ('\n'.join(lines[:-1]),text+'\n'+lines[0],text.replace('LIBC:output.obj','foreign.obj')):
            with self.subTest(map=bad[-60:]),self.assertRaises(ValueError):self.verify(records=records,vendor_map=bad)


if __name__=='__main__':unittest.main()
