"""Whole scanner members, metadata-only placement, state and linked code proof."""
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
import vendor_scan_runtime as scan


class ScannerRuntimeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original=load_target()[1];cls.image=pefile.PE(data=cls.original)
        cls.loaded={p['source']:vendor.read_recipe(ROOT,p['source']) for p in scan.PROFILES.values()}
        archive=(toolchain()/'lib/LIBC.LIB').read_bytes()
        cls.raw={source:next(raw for _,_,raw in archive_records(archive) if sha(raw)==r[0]['member_sha256']) for source,r in cls.loaded.items()}
        cls.records={}
        def record(name,va,owner,fn=False):
            s=cls.image.get_section_by_rva(va-0x400000)
            cls.records[name]=dict(address=va,owner=owner,function=fn,segment=cls.image.sections.index(s)+1,offset=va-0x400000-s.VirtualAddress)
        for p in scan.PROFILES.values():
            for name,(_,rva,_,_) in p['functions'].items():record(name,0x400000+rva,p['owner'],True)
        for name,(_,rva,_,_,_,owner,_) in scan.CALLEES.items():record(name,0x400000+rva,owner,True)
        for _,(alias,va,_,owner,_) in scan.GLOBALS.items():record(alias,va,owner)
        for _,(alias,offset) in scan.DATA_NAMES.items():record(alias,0x4bc590+offset,'crt_scan_input.obj')
        record('_Crt_UninitializedFloatingEntry',0x471530,'crt_float_format.obj',True)

    def verify(self,raw=None,records=None):
        with patch.object(vendor,'read_recipe',side_effect=lambda root,source:self.loaded[source]):
            return scan.verify_linked(ROOT,self.original,raw or self.original,self.records if records is None else records)

    def test_all_payloads_references_and_original_symbol_indexes_survive(self):
        before,after=Coff(self.raw[scan.INPUT]),Coff(self.loaded[scan.INPUT][1])
        aliases={name:values[0] for name,values in scan.GLOBALS.items()}
        expected=[dict(section,relocations=[(off,aliases.get(n,n),kind) for off,n,kind in section['relocations']]) for section in before.sections]
        self.assertEqual(expected,after.sections)
        for name in scan.FUNCTIONS:
            body,refs=before.function(name)
            self.assertEqual((body,[(off,aliases.get(n,n),kind) for off,n,kind in refs]),after.function(name))
        self.assertEqual(sum(len(after.function(n)[0]) for n in scan.FUNCTIONS),3389)
        for index,s in before.symbols.items():
            expected=dict(s,name=aliases.get(s['name'],s['name']))
            if s['name'] in scan.FUNCTIONS:expected['storage']=2
            if index==2:expected['name']='.RTEXT$ZC'
            self.assertEqual(expected,after.symbols[index])
        aliases={s['name']:s['value'] for i,s in after.symbols.items() if i not in before.symbols}
        self.assertEqual(aliases,{'_g_crtScanStringSet':0,'_g_crtScanCharacterSet':8})
        self.assertEqual(after.sections[0]['data'],b' \t-\r]\0\0\0]\0')
        self.assertEqual(self.loaded[scan.ENTRY][1],self.raw[scan.ENTRY])
        self.assertEqual(len(self.loaded[scan.INPUT][2]['metadata_conversion']['promotions']),4)

    def test_whole_recipe_provenance_covers_all_six_functions_and_state(self):
        for source,(r,member,proof,symbols) in self.loaded.items():
            self.assertEqual(proof['member_sha256'],sha(self.raw[source]))
            self.assertEqual(len(proof['original_comparisons']),len(r['functions']))
            self.assertTrue(all(v['state']=='relocation_match' for v in proof['original_comparisons'].values()))
            self.assertEqual(len(proof['external_bindings']),len(r['bindings']))
            if source==scan.INPUT:self.assertEqual(proof['metadata_conversion']['external_symbol_aliases'],{n:v[0] for n,v in scan.GLOBALS.items()})
            self.assertFalse(any(n.startswith('$') for n in symbols))
        p=self.verify()['scan_input']
        self.assertEqual((p['group_bytes'],p['padding_bytes'],p['original_frame_records'],p['highlow_sites']),(3419,30,5,53))
        self.assertEqual((p['writable_state_bytes'],p['external_locale_bytes'],p['floating_callback_bytes']),(10,529,24))

    def test_incomplete_foreign_or_reordered_ownership_fails(self):
        recipe,_,_,_=self.loaded[scan.INPUT]
        for fault in ('extent','missing','duplicate','rva','bindings','state','private','scope'):
            r=deepcopy(recipe);raw=bytearray(self.raw[scan.INPUT])
            if fault=='extent':r['functions'][0]['byte_size']-=1
            elif fault=='missing':r['functions'].pop()
            elif fault=='duplicate':r['functions'].append(deepcopy(r['functions'][0]))
            elif fault=='rva':r['functions'][0]['rva']+=1
            elif fault=='bindings':r['bindings'].reverse()
            elif fault=='state':r['data'][0]['zero_padding']=[6]
            elif fault=='private':raw[struct.unpack_from('<I',raw,8)[0]+43*18+16]=2
            else:r['source_file']='other.c'
            with self.subTest(fault=fault),self.assertRaises(ValueError):scan.order_object(bytes(raw),r)
        with self.assertRaises(ValueError):scan.order_object(self.loaded[scan.INPUT][1],recipe)

    def test_semantic_initializer_requires_every_byte_once(self):
        self.assertEqual(scan.initializer(scan.STATE[0]),Coff(self.raw[scan.INPUT]).sections[0]['data'])
        for fault in ('missing','overlap','bounds'):
            state=deepcopy(scan.STATE[0])
            if fault=='missing':state['zero_padding'].pop()
            elif fault=='overlap':state['strings'][1]['offset']=5
            else:state['strings'][1]['offset']=10
            with self.subTest(fault=fault),self.assertRaises(ValueError):scan.initializer(state)

    def test_callee_exact_abi_source_and_original_hash_are_required(self):
        rows=inventory(ROOT);recipe=self.loaded[scan.INPUT][0]
        for name in ('__isctype','__allmul','_ungetc'):
            at=scan.CALLEES[name][1]
            for change in (dict(abi='wrong'),dict(source_path='decomp/src/menu.c'),dict(code_ranges=[]),dict(routine_sha256='0'*64)):
                altered=[dict(f,**change) if f['rva']==at else f for f in rows]
                with self.subTest(name=name,change=change),patch.object(scan,'inventory',return_value=altered),self.assertRaises(ValueError):scan.binding_addresses(ROOT,recipe)

    def test_external_and_scanset_addresses_need_existing_evidence(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp);(root/'decomp').mkdir();(root/'docs').symlink_to(ROOT/'docs',target_is_directory=True)
            config=json.loads((ROOT/'decomp/matching.json').read_text());r,member,_,_=self.loaded[scan.INPUT]
            for name in ('_g_crtFloatingMain','_g_crtCharacterClass','_g_crtScanStringSet','_g_crtScanCharacterSet'):
                changed=deepcopy(config);changed['global_symbols'][name]['va']+=4
                (root/'decomp/matching.json').write_text(json.dumps(changed))
                with self.subTest(name=name),patch.object(scan,'load_target',return_value=({},self.original)),patch.object(scan,'inventory',return_value=inventory(ROOT)),self.assertRaises(ValueError):
                    if 'Scan' in name:scan.data_addresses(root,r,Coff(member))
                    else:scan.binding_addresses(root,r)

    def test_calls_switch_tables_and_return_bytes_are_checked(self):
        for at in (0x6a800,0x6fbd0+76,0x6fbd0+1179,0x6fbd0+3036,0x6fbd0+3152,0x70870+61,0x708b0+27,0x708e0+16,0x70900+42):
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(at)]^=1
            with self.subTest(rva=hex(at)),self.assertRaises(ValueError):self.verify(bytes(raw))

    def test_all_thirty_group_padding_bytes_are_checked(self):
        for start,length in ((0x70869,7),(0x708ae,2),(0x708d3,13),(0x708f8,8)):
            for at in range(start,start+length):
                raw=bytearray(self.original);raw[self.image.get_offset_from_rva(at)]^=1
                with self.subTest(rva=hex(at)),self.assertRaisesRegex(ValueError,'padding'):self.verify(bytes(raw))

    def test_every_scanset_byte_including_alignment_is_checked(self):
        for i in range(10):
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(0xbc590)+i]^=1
            with self.subTest(offset=i),self.assertRaisesRegex(ValueError,'strings'):self.verify(bytes(raw))

    def test_locale_and_floating_initializers_are_checked(self):
        for at in (0xbc378,0xbc382,0xbc584,0xbc588,0xbbc28,0xbbc3c):
            raw=bytearray(self.original);raw[self.image.get_offset_from_rva(at)]^=1
            with self.subTest(rva=hex(at)),self.assertRaises(ValueError):self.verify(bytes(raw))

    def test_wrong_highlow_kinds_duplicates_and_fpo_fields_are_rejected(self):
        entries=[e for b in self.image.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type and 0x6fbd0<=e.rva<0x7092b]
        for fault in ('kind','duplicate','missing'):
            raw=bytearray(self.original);entry=entries[1]
            value=0 if fault=='missing' else (3<<12)|(entries[0].rva&0xfff) if fault=='duplicate' else (1<<12)|(entry.rva&0xfff)
            struct.pack_into('<H',raw,entry.struct.get_file_offset(),value)
            with self.subTest(fault=fault),self.assertRaisesRegex(ValueError,'HIGHLOW'):self.verify(bytes(raw))
        from windows_debug import FPO
        entry=next(e.struct for e in self.image.DIRECTORY_ENTRY_DEBUG if e.struct.Type==3)
        i=next(i for i,r in enumerate(FPO.iter_unpack(self.original[entry.PointerToRawData:entry.PointerToRawData+entry.SizeOfData])) if r[0]==0x6fbd0)
        raw=bytearray(self.original);raw[entry.PointerToRawData+i*16+12]^=1
        with self.assertRaisesRegex(ValueError,'FPO'):self.verify(bytes(raw))

    def test_function_state_and_callback_owners_are_required(self):
        for name in ('__input','__whiteout','_sscanf','_g_crtScanStringSet','_g_crtFloatingMain','_Crt_UninitializedFloatingEntry'):
            records=deepcopy(self.records);records[name]['owner']='foreign.obj'
            with self.subTest(name=name),self.assertRaises(ValueError):self.verify(records=records)

    def test_vendor_private_function_scope_and_companion_receipts_are_required(self):
        lines=[]
        for name,(_,rva,_,storage) in scan.FUNCTIONS.items():
            if storage==3:lines.append(f' 0001:{rva-0x1000:08x} {name} {0x400000+rva:08x} f LIBC:input.obj')
        text='\n'.join(lines)
        for fault in ('missing','duplicate','owner','receipt'):
            altered=text
            if fault=='missing':altered='\n'.join(lines[1:])
            elif fault=='duplicate':altered+='\n'+lines[0]
            elif fault=='owner':altered=altered.replace('LIBC:input.obj','LIBC:other.obj')
            reason='independent COFF' if fault=='receipt' else 'private function ownership'
            with self.subTest(fault=fault),self.assertRaisesRegex(ValueError,reason):scan.vendor_symbols(ROOT,self.original,altered,{},None)


if __name__=='__main__':unittest.main()
