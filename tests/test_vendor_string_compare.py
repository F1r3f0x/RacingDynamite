"""Whole assembly aliases preserve one strict body and existing locale state."""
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
from windows_tracking import inventory,load_target
import vendor_objects as vendor
import vendor_string_compare as compare


class StringCompareRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.loaded=vendor.read_recipe(ROOT,compare.SOURCE);cls.recipe,cls.derived,cls.proof,_=cls.loaded
        cls.raw=next(raw for _,_,raw in archive_records((toolchain()/'lib/LIBC.LIB').read_bytes()) if sha(raw)==cls.recipe['member_sha256'])
        cls.original=load_target()[1];cls.image=pefile.PE(data=cls.original);cls.records={}
        for name,rva,owner,fn in ((compare.PRIMARY,compare.RVA,'crt_string_compare.obj',True),
            (compare.ALTERNATE,compare.RVA,'crt_string_compare.obj',False),('_tolower',compare.CALLEE_RVA,'crt_case_conversion.obj',True),
            (compare.LOCALE,0xbc6d0,'crt_locale.obj',False)):
            s=cls.image.get_section_by_rva(rva);cls.records[name]=dict(address=0x400000+rva,owner=owner,function=fn,
                segment=cls.image.sections.index(s)+1,offset=rva-s.VirtualAddress)

    def verify(self,raw=None,records=None,**options):
        with patch.object(vendor,'read_recipe',return_value=self.loaded):
            return compare.verify_linked(ROOT,self.original,raw or self.original,self.records if records is None else records,**options)

    def test_reader_stays_strict_while_the_derived_member_has_one_whole_body(self):
        raw=Coff(self.raw)
        with self.assertRaises(ValueError):raw.function(compare.PRIMARY)
        candidate=bytearray(self.raw);struct.pack_into('<I',candidate,56,raw.sections[0]['flags']|0x1000)
        with self.assertRaises(ValueError):Coff(bytes(candidate)).function(compare.PRIMARY)
        derived=Coff(self.derived)
        body,refs=derived.function(compare.PRIMARY)
        self.assertEqual(body,raw.sections[0]['data']);self.assertEqual(len(body),140)
        self.assertEqual(refs,[(14,compare.LOCALE,6),(109,'_tolower',20),(119,'_tolower',20)])
        with self.assertRaises(ValueError):derived.function(compare.ALTERNATE)
        names=[s for s in derived.symbols.values() if s['name'] in (compare.PRIMARY,compare.ALTERNATE)]
        self.assertEqual([(s['name'],s['value'],s['section'],s['storage'],s['type']) for s in names],
            [(compare.PRIMARY,0,1,2,32),(compare.ALTERNATE,0,1,2,0)])
        self.assertEqual([s['data'] for s in raw.sections],[s['data'] for s in derived.sections])
        self.assertEqual(len(self.proof['original_comparisons']),1)

    def test_only_documented_metadata_and_relocation_indexes_change(self):
        before,after=Coff(self.raw),Coff(self.derived)
        mapping=self.proof['metadata_conversion'];self.assertEqual(mapping['symbol_record_order'],compare.PERMUTATION)
        self.assertEqual(mapping['external_symbol_aliases'],{'___lc_handle':compare.LOCALE})
        pointer=struct.unpack_from('<I',self.raw,44)[0]
        for i,(old,new) in enumerate(((6,7),(7,8),(7,8))):
            a=struct.unpack_from('<IIH',self.raw,pointer+10*i);b=struct.unpack_from('<IIH',self.derived,pointer+10*i)
            self.assertEqual(a[1],old);self.assertEqual(b[1],new);self.assertEqual((a[0],a[2]),(b[0],b[2]))
        self.assertEqual(after.sections[1],before.sections[1]);self.assertEqual(after.sections[1]['size'],0)
        with self.assertRaises(ValueError):compare.order_object(self.derived,self.recipe)

    def test_wrong_alias_value_type_entry_or_missing_public_name_fails(self):
        symoff=struct.unpack_from('<I',self.raw,8)[0]
        for fault in ('value','section','type','primary','missing'):
            raw=bytearray(self.raw)
            if fault=='value':struct.pack_into('<I',raw,symoff+9*18+8,1)
            elif fault=='section':struct.pack_into('<h',raw,symoff+9*18+12,2)
            elif fault=='type':struct.pack_into('<H',raw,symoff+9*18+14,0)
            elif fault=='primary':raw[symoff+8*18+16]=3
            else:raw[symoff+9*18:symoff+9*18+8]=b'_foreign'
            with self.subTest(fault=fault),self.assertRaises(ValueError):compare.order_object(bytes(raw),self.recipe)

    def test_partial_extent_foreign_binding_or_alias_recipe_fails(self):
        for fault in ('size','rva','function','alias','binding','state'):
            r=deepcopy(self.recipe)
            if fault=='size':r['functions'][0]['byte_size']-=1
            elif fault=='rva':r['functions'][0]['rva']+=1
            elif fault=='function':r['functions'].append(deepcopy(r['functions'][0]))
            elif fault=='alias':r['code_aliases'][0]['target']='_foreign'
            elif fault=='binding':r['bindings'].reverse()
            else:r['data']=[{}]
            with self.subTest(fault=fault),self.assertRaises(ValueError):compare.order_object(self.raw,r)

    def test_callee_abi_source_range_and_hash_are_bound(self):
        rows=inventory(ROOT)
        for change in (dict(abi='wrong'),dict(classification='game'),dict(source_path=compare.SOURCE),dict(code_ranges=[]),dict(routine_sha256='0'*64)):
            modified=[dict(f,**change) if f['rva']==compare.CALLEE_RVA else f for f in rows]
            with self.subTest(change=change),patch.object(compare,'inventory',return_value=modified),self.assertRaises(ValueError):compare.binding_addresses(ROOT,self.recipe)

    def test_locale_array_uses_the_existing_authenticated_correspondence(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp);(root/'decomp').mkdir();(root/'docs').symlink_to(ROOT/'docs',target_is_directory=True)
            config=json.loads((ROOT/'decomp/matching.json').read_text());config['global_symbols'][compare.LOCALE]['va']+=4
            (root/'decomp/matching.json').write_text(json.dumps(config))
            with patch.object(compare,'load_target',return_value=({},self.original)),patch.object(compare,'inventory',return_value=inventory(ROOT)),self.assertRaises(ValueError):compare.binding_addresses(root,self.recipe)

    def test_whole_original_fixture_checks_code_aliases_locale_and_absent_fpo(self):
        p=self.verify()
        self.assertEqual((p['functions'],p['public_code_names'],p['code_bytes'],p['highlow_sites'],p['relative_calls'],p['locale_initializer_bytes'],p['original_frame_records']),(1,2,140,1,2,28,0))
        self.assertFalse(p['transitive_callee_code_equality_certified'])

    def test_instructions_partial_registers_alignments_and_calls_are_checked(self):
        for offset in (0,14,26,27,38,70,90,91,102,109,119,126,138,139):
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(compare.RVA)+offset]^=1
            with self.subTest(offset=offset),self.assertRaises(ValueError):self.verify(bytes(raw))

    def test_alias_cannot_move_change_owner_or_disappear(self):
        for fault in ('address','segment','owner','missing'):
            records=deepcopy(self.records)
            if fault=='address':records[compare.ALTERNATE]['address']+=1
            elif fault=='segment':records[compare.ALTERNATE]['segment']+=1
            elif fault=='owner':records[compare.ALTERNATE]['owner']='other.obj'
            else:records.pop(compare.ALTERNATE)
            with self.subTest(fault=fault),self.assertRaises((ValueError,KeyError)):self.verify(records=records)

    def test_locale_initializers_and_real_callee_owners_are_checked(self):
        for offset in range(0,28,4):
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(0xbc6d0)+offset]=1
            with self.subTest(offset=offset),self.assertRaises(ValueError):self.verify(bytes(raw))
        for name in ('_tolower',compare.LOCALE):
            records=deepcopy(self.records);records[name]['owner']='foreign.obj'
            with self.subTest(name=name),self.assertRaises(ValueError):self.verify(records=records)

    def test_missing_duplicate_wrong_kind_relocations_and_phantom_frames_fail(self):
        entry=next(e for b in self.image.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.rva==compare.RVA+14 and e.type)
        for kind in (0,1,10):
            raw=bytearray(self.original);struct.pack_into('<H',raw,entry.struct.get_file_offset(),(kind<<12)|(entry.rva&0xfff))
            with self.subTest(kind=kind),self.assertRaisesRegex(ValueError,'HIGHLOW'):self.verify(bytes(raw))
        block=next(b for b in self.image.DIRECTORY_ENTRY_BASERELOC if entry in b.entries)
        other=next(e for e in block.entries if e is not entry)
        raw=bytearray(self.original);struct.pack_into('<H',raw,other.struct.get_file_offset(),(3<<12)|(entry.rva&0xfff))
        with self.assertRaisesRegex(ValueError,'HIGHLOW'):self.verify(bytes(raw))
        debug=next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        raw=bytearray(self.original);struct.pack_into('<I',raw,debug.PointerToRawData,compare.RVA)
        with self.assertRaisesRegex(ValueError,'FPO'):self.verify(bytes(raw))

    def test_vendor_uses_original_public_aliases_and_library_data_owners(self):
        records=deepcopy(self.records)
        for n in (compare.PRIMARY,compare.ALTERNATE):records[n]['owner']='LIBC:stricmp.obj';records[n]['function']=True
        records['_tolower']['owner']='LIBC:tolower.obj'
        records['___lc_handle']=dict(records.pop(compare.LOCALE),owner='LIBC:nlsdata2.obj')
        self.assertEqual(self.verify(records=records,vendor=True)['public_code_names'],2)
        with self.assertRaises(ValueError):self.verify(records=records)


if __name__=='__main__':unittest.main()
