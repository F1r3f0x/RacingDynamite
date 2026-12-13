"""Whole extended parser, code-label APIs, native tables/frames and locale."""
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
import vendor_float_parser as parser
import vendor_objects as vendor


class ExtendedParserRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.loaded=vendor.read_recipe(ROOT,parser.SOURCE);cls.recipe,cls.derived,cls.proof,_=cls.loaded
        cls.raw=next(raw for _,_,raw in archive_records((toolchain()/'lib/LIBC.LIB').read_bytes()) if sha(raw)==cls.recipe['member_sha256'])
        cls.original=load_target()[1];cls.image=pefile.PE(data=cls.original);cls.records={}
        def put(name,rva,owner,fn=False):
            s=cls.image.get_section_by_rva(rva);cls.records[name]=dict(address=0x400000+rva,owner=owner,function=fn,segment=cls.image.sections.index(s)+1,offset=rva-s.VirtualAddress)
        for n,(_,rva,_,_) in parser.FUNCTIONS.items():put(n,rva,'crt_float_parser.obj',True)
        for a in parser.ALIASES:put(a['coff_symbol'],parser.FUNCTIONS[a['target']][1],'crt_float_parser.obj')
        for n,(logical,rva,_,_,_,owner,_) in parser.CALLEES.items():put('_'+logical,rva,owner,True)
        for n,(alias,va,_) in parser.GLOBALS.items():put(alias,va-0x400000,'crt_locale.obj')

    def verify(self,raw=None,records=None,**options):
        with patch.object(vendor,'read_recipe',return_value=self.loaded):
            return parser.verify_linked(ROOT,self.original,raw or self.original,self.records if records is None else records,**options)

    def test_only_symbol_names_and_new_code_labels_change(self):
        before,after=Coff(self.raw),Coff(self.derived)
        expected=[dict(s,relocations=[(o,parser.EXTERNAL_ALIASES.get(n,n),k) for o,n,k in s['relocations']]) for s in before.sections]
        self.assertEqual(after.sections,expected)
        for n in parser.FUNCTIONS:
            body,refs=before.function(n);self.assertEqual(after.function(n),(body,[(o,parser.EXTERNAL_ALIASES.get(s,s),k) for o,s,k in refs]))
        for i,s in before.symbols.items():self.assertEqual(after.symbols[i],dict(s,name=parser.EXTERNAL_ALIASES.get(s['name'],s['name'])))
        added=[s for i,s in after.symbols.items() if i not in before.symbols]
        self.assertEqual([(s['name'],s['section'],s['value'],s['storage'],s['type']) for s in added],
            [('_Crt_StringToExtended',1,0,2,0),('_Crt_StringToLongDouble',3,0,2,0)])
        for a in parser.ALIASES:
            with self.assertRaises(ValueError):after.function(a['coff_symbol'])
        self.assertEqual(len(self.proof['original_comparisons']),2)
        self.assertTrue(all(p['state']=='relocation_match' for p in self.proof['original_comparisons'].values()))

    def test_external_ranges_retain_complete_original_identity_without_source_maps(self):
        config=json.loads((ROOT/'decomp/matching.json').read_text());rows=inventory(ROOT)
        physical=json.loads((ROOT/'decomp/runtime_providers.json').read_text())['physical_regions']
        for name,(_,rva,size,_) in parser.FUNCTIONS.items():
            f=next(f for f in rows if f['rva']==rva)
            self.assertEqual(f['code_ranges'],[dict(rva=rva,byte_size=size)])
            self.assertIsNone(f['source_path']);self.assertEqual(f['runtime_provider'],parser.SOURCE)
            self.assertEqual(f['analysis_stage'],'analyzed')
            self.assertNotIn(hex(rva),config.get('object_regions',{}))
            self.assertEqual([r for r in physical if r['rva']==rva],
                [dict(rva=rva,byte_size=size,symbol=name,sha256=sha(self.image.get_data(rva,size)))])
            self.assertEqual(len(Coff(self.derived).function(name)[0]),size)
        self.assertEqual(self.proof['metadata_conversion']['external_symbol_aliases'],parser.EXTERNAL_ALIASES)

    def test_partial_missing_or_foreign_function_alias_and_state_fail(self):
        for fault in ('size','rva','missing','duplicate','alias','bindings','state'):
            r=deepcopy(self.recipe)
            if fault=='size':r['functions'][0]['byte_size']-=1
            elif fault=='rva':r['functions'][0]['rva']+=1
            elif fault=='missing':r['functions'].pop()
            elif fault=='duplicate':r['functions'][-1]=deepcopy(r['functions'][0])
            elif fault=='alias':r['code_aliases'][0]['target']='foreign'
            elif fault=='bindings':r['bindings'].reverse()
            else:r['data']=[{}]
            with self.subTest(fault=fault),self.assertRaises(ValueError):parser.order_object(self.raw,r)
        with self.assertRaises(ValueError):parser.order_object(self.derived,self.recipe)

    def test_external_types_and_frame_targets_cannot_change(self):
        c=Coff(self.raw);symoff=struct.unpack_from('<I',self.raw,8)[0]
        for fault in ('type','visibility','fpo'):
            raw=bytearray(self.raw)
            if fault=='type':struct.pack_into('<H',raw,symoff+27*18+14,32)
            elif fault=='visibility':raw[symoff+4*18+16]=3
            else:
                pointer=struct.unpack_from('<I',raw,20+40+24)[0];struct.pack_into('<I',raw,pointer+4,42)
            with self.subTest(fault=fault),self.assertRaises(ValueError):parser.order_object(bytes(raw),self.recipe)

    def test_callee_exact_ownership_abi_region_and_hash_are_required(self):
        rows=inventory(ROOT)
        for name in ('___mtold12','__ld12told','___multtenpow12'):
            rva=parser.CALLEES[name][1]
            for change in (dict(source_path=parser.SOURCE),dict(abi='wrong'),dict(classification='game'),dict(code_ranges=[]),dict(routine_sha256='0'*64)):
                altered=[dict(f,**change) if f['rva']==rva else f for f in rows]
                with self.subTest(name=name,change=change),patch.object(parser,'inventory',return_value=altered),self.assertRaises(ValueError):parser.binding_addresses(ROOT,self.recipe)

    def test_locale_binding_requires_existing_authored_correspondences(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp);(root/'decomp').mkdir();(root/'docs').symlink_to(ROOT/'docs',target_is_directory=True)
            config=json.loads((ROOT/'decomp/matching.json').read_text())
            for n,(alias,_,_) in parser.GLOBALS.items():
                changed=deepcopy(config);changed['global_symbols'][alias]['va']+=4
                (root/'decomp/matching.json').write_text(json.dumps(changed))
                with self.subTest(name=n),patch.object(parser,'load_target',return_value=({},self.original)),patch.object(parser,'inventory',return_value=inventory(ROOT)),self.assertRaises(ValueError):parser.binding_addresses(root,self.recipe)

    def test_complete_original_fixture_includes_all_code_padding_locale_and_frames(self):
        p=self.verify();self.assertEqual((p['functions'],p['code_bytes'],p['group_bytes'],p['padding_bytes'],p['original_frame_records'],p['legacy_api_labels'],p['external_locale_bytes']),(2,1940,1945,5,2,2,529))
        self.assertEqual(p['highlow_sites'],49);self.assertFalse(p['transitive_callee_code_equality_certified'])

    def test_instructions_all_table_forms_and_wrapper_calls_are_checked(self):
        for at in (0x74030,0x74030+104,0x74030+400,0x74030+1311,0x74030+1576,0x74030+1624,0x74030+1708,0x74030+1788,0x74780+31,0x74780+51,0x74780+72):
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(at)]^=1
            with self.subTest(rva=hex(at)),self.assertRaises(ValueError):self.verify(bytes(raw))

    def test_every_inter_function_alignment_byte_is_checked(self):
        for at in range(0x7477b,0x74780):
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(at)]^=1
            with self.subTest(rva=hex(at)),self.assertRaisesRegex(ValueError,'padding'):self.verify(bytes(raw))

    def test_locale_and_code_label_placement_are_not_inferred_from_calls(self):
        for at in (0xbc378,0xbc382,0xbc584,0xbc588):
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(at)]^=1
            with self.subTest(rva=hex(at)),self.assertRaises(ValueError):self.verify(bytes(raw))
        for n in ('_Crt_StringToExtended','_Crt_StringToLongDouble'):
            records=deepcopy(self.records);records[n]['address']+=4
            with self.subTest(alias=n),self.assertRaisesRegex(ValueError,'label'):self.verify(records=records)
        for n in ('___strgtold12','___STRINGTOLD','_Crt_ConvertExtendedLongDouble','_g_crtMultibyteMax'):
            records=deepcopy(self.records);records[n]['owner']='foreign.obj'
            with self.subTest(name=n),self.assertRaises(ValueError):self.verify(records=records)

    def test_raw_highlow_duplicates_missing_sites_and_native_frames_are_checked(self):
        entries=[e for b in self.image.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type and parser.GROUP_RVA<=e.rva<parser.GROUP_RVA+parser.GROUP_SIZE]
        for fault in ('missing','kind','duplicate'):
            raw=bytearray(self.original);entry=entries[1]
            value=0 if fault=='missing' else (1<<12)|(entry.rva&0xfff) if fault=='kind' else (3<<12)|(entries[0].rva&0xfff)
            struct.pack_into('<H',raw,entry.struct.get_file_offset(),value)
            with self.subTest(fault=fault),self.assertRaisesRegex(ValueError,'HIGHLOW'):self.verify(bytes(raw))
        from windows_debug import FPO
        entry=next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        for rva in (0x74030,0x74780):
            i=next(i for i,r in enumerate(FPO.iter_unpack(self.original[entry.PointerToRawData:entry.PointerToRawData+entry.SizeOfData])) if r[0]==rva)
            raw=bytearray(self.original);raw[entry.PointerToRawData+16*i+12]^=1
            with self.subTest(rva=hex(rva)),self.assertRaisesRegex(ValueError,'FPO'):self.verify(bytes(raw))

    def test_raw_vendor_member_needs_no_legacy_api_export(self):
        records={}
        for n in parser.FUNCTIONS:records[n]=dict(self.records[n],owner='LIBC:strgtold.obj')
        for n,(logical,_,_,_,_,_,owner) in parser.CALLEES.items():records[n]=dict(self.records['_'+logical],owner=owner)
        for n,(alias,_,owner) in parser.GLOBALS.items():records[n]=dict(self.records[alias],owner=owner)
        p=self.verify(records=records,vendor=True);self.assertEqual(p['legacy_api_labels'],0)
        self.assertEqual(p['functions'],2)


if __name__=='__main__':unittest.main()
