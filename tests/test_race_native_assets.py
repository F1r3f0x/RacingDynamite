"""Whole native asset guards; synthetic debug/data fixtures are never producers."""
from copy import deepcopy
from pathlib import Path
import struct
import sys
from types import SimpleNamespace as NS
import unittest
from unittest.mock import patch

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import race_native_assets as f
from matching_core import Coff,sha
from windows_debug import FPO,debug_overlay
from windows_tracking import load_target


def debug_fixture(name, fields=None):
    r=f.REGIONS[name];payload=FPO.pack(*(fields or (0,r.size,0,r.arguments,0)))
    text=name.encode()+b'\0'
    return (struct.pack('<HHIIIHH',0x14c,1,0,86,1,0,0)+b'.debug$F'+
            struct.pack('<IIIIIIHHI',0,0,16,60,76,0,1,0,0x42101048)+payload+
            struct.pack('<IIH',0,0,7)+struct.pack('<IIIhHBB',0,4,0,0,0x20,2,0)+
            struct.pack('<I',4+len(text))+text)


def text_fixture(span):
    data=span.payload()
    obj=NS(symbols={0:dict(name=span.symbol,section=1,value=0)},
           sections=[dict(size=span.size,data=data,flags=0xc0400040,relocations=[])])
    obj.operands=b''.join(struct.pack('<I',off)for off,_,_ in span.fields)
    obj.refs=[(4*i,span.symbol,6)for i in range(len(span.fields))]
    obj.function=lambda _:(obj.operands,obj.refs)
    return obj


class NativeAssetTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _,cls.original=load_target();cls.pe=pefile.PE(data=cls.original)
        cls.addresses={'_g_raceTrialLimitFlag563C60':0x563c60,'__close':0x46a9d0,
                       **{s.symbol:0x400000+s.rva for s in f.TEXTS}}
        cls.codes={n:cls.pe.get_data(r.rva,r.size)for n,r in f.REGIONS.items()}
        cls.symbols={n:dict(address=0x400000+r.rva,function=True,owner=Path(r.source).stem+'.obj')
                     for n,r in f.REGIONS.items()}
        cls.symbols.update({s.symbol:dict(address=0x400000+s.rva,function=False,owner=Path(s.source).stem+'.obj')
                            for s in f.TEXTS})
        cls.symbols[f.DECIMAL_FORMAT]=dict(address=0x400000+f.DECIMAL_RVA,function=False,owner='race_player_hud.obj')
        cls.symbols[f.CONFIG_NUMERIC]=dict(address=0x400000+f.CONFIG_NUMERIC_RVA,function=False,owner='race.obj')
        cls.symbols[f.CONFIG_FUNCTION]=dict(address=0x400000+f.CONFIG_RVA,function=True,owner='race.obj')
        cls.symbols[f.DOPPLER_NUMERIC]=dict(address=0x400000+f.DOPPLER_NUMERIC_RVA,function=False,owner='race.obj')
        cls.symbols[f.DOPPLER_FUNCTION]=dict(address=0x400000+f.DOPPLER_RVA,function=True,owner='race.obj')

    def test_original_frames_are_derived_and_equal_native_fpo_rows(self):
        rows=list(FPO.iter_unpack(debug_overlay(self.original)[2]))
        for name,r in f.REGIONS.items():
            frame=f.original_frame(name,self.codes[name],0x400000+r.rva,self.addresses)
            self.assertEqual(frame,f.frame_fields(name));self.assertIn((r.rva,*frame[1:]),rows)
        self.assertEqual(f.frame_fields(f.POINT),(0,497,2,2,0x1407))
        self.assertEqual(f.frame_fields(f.GHOST),(0,713,12,0,0x1410))
        self.assertEqual(f.frame_fields(f.HUD),(0,997,0,0,0x0202))

    def test_every_entry_byte_and_return_tail_are_required(self):
        for name,r in f.REGIONS.items():
            ins=list(Cs(CS_ARCH_X86,CS_MODE_32).disasm(self.codes[name],0))
            offsets=set(range(r.prologue))
            tail=7 if name==f.POINT else 6 if name==f.HUD else 6
            offsets.update(range(ins[-tail].address,r.size))
            for off in offsets:
                raw=bytearray(self.codes[name]);raw[off]^=1
                with self.subTest(name=name,offset=off),self.assertRaises(ValueError):
                    f.original_frame(name,bytes(raw),0x400000+r.rva,self.addresses)

    def test_wrong_global_callee_and_partial_body_cannot_describe_a_frame(self):
        for name,key in [(f.GHOST,'_g_raceTrialLimitFlag563C60'),(f.HUD,'__close')]:
            addresses=dict(self.addresses);addresses[key]+=4;r=f.REGIONS[name]
            with self.assertRaises(ValueError):f.original_frame(name,self.codes[name],0x400000+r.rva,addresses)
        for name,r in f.REGIONS.items():
            for body in [self.codes[name][:-1],self.codes[name]+b'\x90',b'\xc3'+self.codes[name][1:]]:
                with self.assertRaises(ValueError):f.original_frame(name,body,0x400000+r.rva,self.addresses)

    def test_frame_binding_changes_only_qualified_debug_fields(self):
        for name,r in f.REGIONS.items():
            raw=debug_fixture(name);out=f.bind_frames(raw,r.source,{name:f.frame_fields(name)})
            self.assertEqual(Coff(raw).symbols,Coff(out).symbols)
            self.assertEqual(Coff(raw).sections[0]['relocations'],Coff(out).sections[0]['relocations'])
            self.assertEqual(FPO.unpack(Coff(out).sections[0]['data']),f.frame_fields(name))
            self.assertTrue({i for i,(a,b)in enumerate(zip(raw,out))if a!=b}<={68,69,70,71,74,75})

    def test_partial_foreign_and_changed_placeholders_are_rejected(self):
        for name,r in f.REGIONS.items():
            for frames in [{},{name:(0,r.size,999,r.arguments,0)},{'foreign':f.frame_fields(name)}]:
                with self.assertRaises(ValueError):f.bind_frames(debug_fixture(name),r.source,frames)
            bad=debug_fixture(name,(0,r.size,1,r.arguments,0))
            with self.assertRaises(ValueError):f.bind_frames(bad,r.source,{name:f.frame_fields(name)})

    def test_source_checks_require_whole_comparison_and_original_fpo(self):
        for name,r in f.REGIONS.items():
            obj=NS(data=debug_fixture(name),function=lambda _,n=name:(self.codes[n],[]))
            with patch.object(f,'compare_function',return_value=dict(state='different')):
                with self.assertRaisesRegex(ValueError,'complete matching'):f.verify_source(obj,r.source,self.original,self.addresses)
            with patch.object(f,'compare_function',return_value=dict(state='relocation_match')):
                self.assertEqual(f.verify_source(obj,r.source,self.original,self.addresses),{name:f.frame_fields(name)})
                row=next(x.struct for x in self.pe.DIRECTORY_ENTRY_DEBUG if x.struct.Type==3)
                rows=list(FPO.iter_unpack(self.original[row.PointerToRawData:row.PointerToRawData+row.SizeOfData]))
                index=next(i for i,v in enumerate(rows)if v[0]==r.rva)
                raw=bytearray(self.original);raw[row.PointerToRawData+16*index+8]^=1
                with self.assertRaisesRegex(ValueError,'FPO'):f.verify_source(obj,r.source,bytes(raw),self.addresses)

    def test_partial_adoption_cannot_omit_another_native_owner(self):
        expected={(r.source,n):r for n,r in f.REGIONS.items()}
        self.assertFalse(f.require_scope({'decomp/src/unrelated.c':{}},{}))
        self.assertTrue(f.require_scope({s:{}for s in f.SOURCES},expected))
        with self.assertRaises(ValueError):f.require_scope({next(iter(f.SOURCES)):{}},expected)
        with self.assertRaises(ValueError):f.require_scope({s:{}for s in f.SOURCES},{})

    def test_complete_writable_text_and_every_field_operand(self):
        for span in f.TEXTS:
            obj=text_fixture(span)
            proof=f.verify_text_owner(obj,span.source,self.original,self.addresses)[span.symbol]
            self.assertEqual(proof['initialized_bytes'],span.size)
            self.assertEqual(proof['native_references'],len(span.fields))
            self.assertEqual(self.pe.get_data(span.rva,span.size),span.payload())

    def test_text_permissions_extent_storage_and_original_correspondence_fail_closed(self):
        for span in f.TEXTS:
            for fault in ['bytes','extent','flags','relocation','offset','address']:
                obj=text_fixture(span);addresses=dict(self.addresses)
                if fault=='bytes':obj.sections[0]['data']=b'!'+obj.sections[0]['data'][1:]
                elif fault=='extent':obj.sections[0]['size']+=1
                elif fault=='flags':obj.sections[0]['flags']=0x40400040
                elif fault=='relocation':obj.sections[0]['relocations']=[(0,'pointer',6)]
                elif fault=='offset':obj.symbols[0]['value']=1
                else:addresses[span.symbol]+=1
                with self.subTest(span=span.symbol,fault=fault),self.assertRaises(ValueError):
                    f.verify_text_owner(obj,span.source,self.original,addresses)

    def test_missing_duplicate_foreign_and_wrong_kind_text_operands_fail(self):
        for span in f.TEXTS:
            for fault in ['missing','duplicate','offset','kind','out_of_range']:
                obj=text_fixture(span)
                if fault=='missing':obj.refs.pop()
                elif fault=='duplicate':obj.refs.append(obj.refs[0])
                elif fault=='offset':obj.operands=struct.pack('<I',1)+obj.operands[4:]
                elif fault=='kind':obj.refs[0]=(0,span.symbol,20)
                else:obj.refs[0]=(len(obj.operands),span.symbol,6)
                with self.subTest(fault=fault),self.assertRaises(ValueError):
                    f.verify_text_owner(obj,span.source,self.original,self.addresses)

    def test_duplicate_retired_and_foreign_text_storage_is_rejected(self):
        for span in f.TEXTS:
            obj=text_fixture(span)
            with self.assertRaises(ValueError):f.check_text_duplicates(obj,'decomp/src/foreign.c')
            obj.symbols[1]=dict(name=next(iter(f.RETIRED)),section=1,value=0)
            with self.assertRaises(ValueError):f.check_text_duplicates(obj,span.source)
            obj=text_fixture(span);obj.sections.append(dict(data=span.fields[0][1],size=len(span.fields[0][1])))
            with self.assertRaises(ValueError):f.check_text_duplicates(obj,span.source)

    def private_fixture(self):
        data=bytearray(f.READONLY_SIZE)
        for _,offset,_,value in f.PRIVATE:data[offset:offset+8]=struct.pack('<d',value)
        data[f.CONFIG_NUMERIC_OFFSET:f.CONFIG_NUMERIC_OFFSET+64]=f.config_numeric_payload()
        data[f.DOPPLER_NUMERIC_OFFSET:f.DOPPLER_NUMERIC_OFFSET+56]=f.doppler_numeric_payload()
        obj=NS(symbols={i:dict(name=name,value=offset,section=1,storage=3)
                        for i,(name,offset,_,_)in enumerate(f.PRIVATE)},
               sections=[dict(size=f.READONLY_SIZE,data=bytes(data),flags=0x40400040,relocations=[])])
        obj.symbols[len(f.PRIVATE)]=dict(name=f.CONFIG_NUMERIC,value=f.CONFIG_NUMERIC_OFFSET,section=1,storage=2)
        obj.symbols[len(f.PRIVATE)+1]=dict(name=f.DOPPLER_NUMERIC,value=f.DOPPLER_NUMERIC_OFFSET,section=1,storage=2)
        code=bytearray(f.CONFIG_SIZE)
        for at,field,_ in f.CONFIG_SITES:struct.pack_into('<I',code,at,field)
        obj.operands=bytes(code);obj.refs=[(at,f.CONFIG_NUMERIC,6)for at,_,_ in f.CONFIG_SITES]
        code=bytearray(f.DOPPLER_SIZE)
        for at,field,_ in f.DOPPLER_SITES:struct.pack_into('<I',code,at,field)
        obj.doppler_operands=bytes(code);obj.doppler_refs=[(at,f.DOPPLER_NUMERIC,6)for at,_,_ in f.DOPPLER_SITES]
        obj.function=lambda name:(obj.doppler_operands,obj.doppler_refs)if name==f.DOPPLER_FUNCTION else(obj.operands,obj.refs)
        return obj,{**{name:va for name,_,va,_ in f.PRIVATE},f.CONFIG_NUMERIC:0x400000+f.CONFIG_NUMERIC_RVA,
                    f.DOPPLER_NUMERIC:0x400000+f.DOPPLER_NUMERIC_RVA},sha(bytes(data))

    def test_private_renames_require_full_unchanged_contribution_and_numeric_roles(self):
        obj,addresses,digest=self.private_fixture()
        with patch.object(f,'READONLY_SHA256',digest):
            self.assertEqual(f.verify_private_aliases(obj,self.original,addresses)['verified_private_identities'],7)
            for fault in ['other_bytes','numeric_bytes','size','flags','relocation','offset','address','storage']:
                bad=deepcopy(obj);a=dict(addresses)
                if fault in ('other_bytes','numeric_bytes'):
                    at=0 if fault=='other_bytes'else f.PRIVATE[0][1]
                    b=bytearray(bad.sections[0]['data']);b[at]^=1;bad.sections[0]['data']=bytes(b)
                elif fault=='size':bad.sections[0]['size']-=1
                elif fault=='flags':bad.sections[0]['flags']|=0x80000000
                elif fault=='relocation':bad.sections[0]['relocations']=[(0,'pointer',6)]
                elif fault=='offset':bad.symbols[0]['value']+=8
                elif fault=='address':a[f.PRIVATE[0][0]]+=8
                else:bad.symbols[0]['storage']=2
                with self.subTest(fault=fault),self.assertRaises(ValueError):
                    f.verify_private_aliases(bad,self.original,a)

    def test_legacy_trailer_cannot_duplicate_canonical_doppler_numeric_view(self):
        obj,addresses,digest=self.private_fixture()
        # Data-only negative fixture, never compiled or linked into production.
        obj.sections[0]['data']+=bytes(4)+struct.pack('<d',1.0)
        obj.sections[0]['size']+=12
        with patch.object(f,'READONLY_SHA256',digest):
            with self.assertRaisesRegex(ValueError,'complete private readonly'):
                f.verify_private_aliases(obj,self.original,addresses)

    def test_unused_original_configuration_numbers_and_zero_cells_are_required(self):
        obj,addresses,digest=self.private_fixture()
        self.assertEqual(f.verify_config_numeric(obj,self.original,addresses)['initialized_bytes'],64)
        self.assertEqual(self.pe.get_data(f.CONFIG_NUMERIC_RVA+48,8),struct.pack('<d',25600.0))
        for offset in (0,8,24,32,48,56):
            bad=deepcopy(obj);data=bytearray(bad.sections[0]['data']);data[f.CONFIG_NUMERIC_OFFSET+offset]^=1
            bad.sections[0]['data']=bytes(data)
            with self.subTest(offset=offset),self.assertRaisesRegex(ValueError,'including unused cells'):
                f.verify_config_numeric(bad,self.original,addresses)

    def test_configuration_numeric_owner_extent_and_three_operand_addends_are_required(self):
        for fault in ('missing','offset','address','flags','duplicate','addend','missing_ref','extra_ref'):
            obj,addresses,_=self.private_fixture();numeric=len(f.PRIVATE)
            if fault=='missing':obj.symbols.pop(numeric)
            elif fault=='offset':obj.symbols[numeric]['value']+=8
            elif fault=='address':addresses[f.CONFIG_NUMERIC]+=8
            elif fault=='flags':obj.sections[0]['flags']|=0x80000000
            elif fault=='duplicate':obj.symbols[numeric+2]=dict(name=next(iter(f.CONFIG_OLD_LOCALS)),section=1,storage=3,value=0)
            elif fault=='addend':
                code=bytearray(obj.operands);struct.pack_into('<I',code,f.CONFIG_SITES[1][0],48);obj.operands=bytes(code)
            elif fault=='missing_ref':obj.refs=obj.refs[:-1]
            else:obj.refs.append((0,f.CONFIG_NUMERIC,6))
            with self.subTest(fault=fault),self.assertRaises(ValueError):f.verify_config_numeric(obj,self.original,addresses)

    def test_doppler_unit_and_opaque_zero_cells_are_required_without_direct_reads(self):
        obj,addresses,_=self.private_fixture()
        result=f.verify_doppler_numeric(obj,self.original,addresses)
        self.assertEqual((result['initialized_bytes'],result['native_references']),(56,8))
        self.assertEqual(self.pe.get_data(f.DOPPLER_NUMERIC_RVA+24,8),struct.pack('<d',1.0))
        self.assertEqual(self.pe.get_data(f.DOPPLER_NUMERIC_RVA+32,8),bytes(8))
        for offset in (24,32):
            bad=deepcopy(obj);data=bytearray(bad.sections[0]['data']);data[f.DOPPLER_NUMERIC_OFFSET+offset]^=1
            bad.sections[0]['data']=bytes(data)
            with self.subTest(offset=offset),self.assertRaisesRegex(ValueError,'including unused cells'):
                f.verify_doppler_numeric(bad,self.original,addresses)

    def test_doppler_source_requires_canonical_owner_and_all_eight_addends(self):
        for fault in ('missing','offset','address','flags','duplicate','addend','missing_ref','extra_ref','extent'):
            obj,addresses,_=self.private_fixture();numeric=len(f.PRIVATE)+1
            if fault=='missing':obj.symbols.pop(numeric)
            elif fault=='offset':obj.symbols[numeric]['value']+=8
            elif fault=='address':addresses[f.DOPPLER_NUMERIC]+=8
            elif fault=='flags':obj.sections[0]['flags']|=0x80000000
            elif fault=='duplicate':obj.symbols[numeric+1]=dict(name=next(iter(f.DOPPLER_OLD_SYMBOLS)),section=1,storage=2,value=0)
            elif fault=='addend':
                code=bytearray(obj.doppler_operands);struct.pack_into('<I',code,f.DOPPLER_SITES[1][0],24);obj.doppler_operands=bytes(code)
            elif fault=='missing_ref':obj.doppler_refs=obj.doppler_refs[:-1]
            elif fault=='extra_ref':obj.doppler_refs.append((0,f.DOPPLER_NUMERIC,6))
            else:obj.doppler_operands=obj.doppler_operands[:-1]
            with self.subTest(fault=fault),self.assertRaises(ValueError):f.verify_doppler_numeric(obj,self.original,addresses)

    def test_linked_doppler_unused_cells_and_actual_operands_are_required(self):
        for offset in (24,32):
            raw=bytearray(self.original);raw[self.pe.get_offset_from_rva(f.DOPPLER_NUMERIC_RVA+offset)]^=1
            with self.subTest(offset=offset),self.assertRaisesRegex(ValueError,'Doppler numeric'):
                f.verify_linked(self.original,bytes(raw),self.symbols)
        raw=bytearray(self.original)
        at=self.pe.get_offset_from_rva(f.DOPPLER_RVA+f.DOPPLER_SITES[1][0])
        struct.pack_into('<I',raw,at,0x400000+f.DOPPLER_NUMERIC_RVA+24)
        with self.assertRaisesRegex(ValueError,'Doppler numeric original/linked operand'):
            f.verify_linked(self.original,bytes(raw),self.symbols)

    def test_shared_format_rejects_a_displaced_pause_argument(self):
        image = pefile.PE(data=self.original)
        raw = bytearray(self.original)
        push = image.get_offset_from_rva(0x38728)
        struct.pack_into('<I', raw, push + 1, image.OPTIONAL_HEADER.ImageBase + f.DECIMAL_RVA + 1)
        with self.assertRaisesRegex(ValueError, 'six relocated format arguments'):
            f.verify_linked(self.original, bytes(raw), self.symbols)

    def test_linked_frames_text_and_ownership_are_all_mandatory(self):
        self.assertEqual(set(f.verify_linked(self.original,self.original,self.symbols)),set(f.REGIONS)|{t.symbol for t in f.TEXTS}|{f.CONFIG_NUMERIC,f.DOPPLER_NUMERIC,f.DECIMAL_FORMAT})
        for name in self.symbols:
            symbols=deepcopy(self.symbols);symbols[name]['owner']='foreign.obj'
            with self.subTest(name=name),self.assertRaises(ValueError):f.verify_linked(self.original,self.original,symbols)
        for span in f.TEXTS:
            raw=bytearray(self.original);raw[self.pe.get_offset_from_rva(span.rva)]^=1
            with self.assertRaises(ValueError):f.verify_linked(self.original,bytes(raw),self.symbols)

    def test_linked_fpo_and_text_pointer_relocations_cannot_be_ignored(self):
        debug=next(x.struct for x in self.pe.DIRECTORY_ENTRY_DEBUG if x.struct.Type==3)
        rows=list(FPO.iter_unpack(self.original[debug.PointerToRawData:debug.PointerToRawData+debug.SizeOfData]))
        for name,r in f.REGIONS.items():
            index=next(i for i,v in enumerate(rows)if v[0]==r.rva);raw=bytearray(self.original)
            raw[debug.PointerToRawData+16*index+8]^=1
            with self.assertRaisesRegex(ValueError,'frame'):f.verify_linked(self.original,bytes(raw),self.symbols)
        for span in f.TEXTS:
            # The real PE relocation mutation is detected without a patched image reader.
            block=next(b for b in self.pe.DIRECTORY_ENTRY_BASERELOC if any(e.type==3 for e in b.entries))
            entry=next(e for e in block.entries if e.type==3)
            raw=bytearray(self.original)
            struct.pack_into('<I',raw,block.struct.get_file_offset(),span.rva&~0xfff)
            struct.pack_into('<H',raw,entry.struct.get_file_offset(),0x3000|(span.rva&0xfff))
            with self.assertRaisesRegex(ValueError,'relocation'):f.verify_linked(self.original,bytes(raw),self.symbols)


if __name__=='__main__':unittest.main()
