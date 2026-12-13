"""Native sprite/billboard frame guards; fixtures never enter a production link."""
from copy import deepcopy
from pathlib import Path
import struct
import sys
from types import SimpleNamespace as NS
import unittest
from unittest.mock import patch

from capstone import Cs,CS_ARCH_X86,CS_MODE_32
import pefile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import race_particle_frames as f
from matching_core import Coff
from windows_debug import FPO,debug_overlay
from windows_tracking import load_target


def debug_fixture(fields=None):
    strings=bytearray();symbols=bytearray();headers=bytearray();chunks=bytearray()
    count=len(f.REGIONS);start=20+40*count
    for index,(name,r)in enumerate(f.REGIONS.items()):
        symbols+=struct.pack('<IIIhHBB',0,4+len(strings),0,0,0x20,2,0)
        strings+=name.encode()+b'\0'
        raw=start+len(chunks);rel=raw+16
        headers+=b'.debug$F'+struct.pack('<IIIIIIHHI',0,0,16,raw,rel,0,1,0,0x42101048)
        chunks+=FPO.pack(*((fields or {}).get(name,(0,r.size,0,r.arguments,0))))
        chunks+=struct.pack('<IIH',0,index,7)
    sym=start+len(chunks)
    return (struct.pack('<HHIIIHH',0x14c,count,0,sym,count,0,0)+headers+chunks+
            symbols+struct.pack('<I',4+len(strings))+strings)



class ParticleFrameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _,cls.original=load_target();cls.pe=pefile.PE(data=cls.original)
        cls.codes={name:cls.pe.get_data(r.rva,r.size)for name,r in f.REGIONS.items()}
        cls.frames={name:f.frame_fields(name)for name in f.REGIONS}
        cls.symbols={name:dict(address=0x400000+r.rva,function=True,owner='race.obj')
                     for name,r in f.REGIONS.items()}

    def test_original_instructions_derive_all_native_fpo_rows(self):
        rows=list(FPO.iter_unpack(debug_overlay(self.original)[2]))
        for name,r in f.REGIONS.items():
            fields=f.original_frame(name,self.codes[name],0x400000+r.rva)
            self.assertEqual(fields,self.frames[name]);self.assertIn((r.rva,*fields[1:]),rows)
        self.assertEqual(self.frames[f.INTEGER],(0,703,0,2,0x140a))
        self.assertEqual(self.frames[f.FLOATING],(0,695,1,2,0x1411))
        self.assertEqual(self.frames[f.BILLBOARD],(0,767,5,2,0x1407))
        self.assertEqual(self.frames[f.DOPPLER],(0,681,6,0,0x1416))
        self.assertEqual(self.frames[f.QUAD],(0,831,18,2,0x140c))
        self.assertEqual(self.frames[f.ELIMINATION],(0,898,1,1,0x1417))
        self.assertEqual(self.frames[f.ATTACHED],(0,880,7,2,0x140c))
        self.assertEqual(self.frames[f.BURST],(0,790,1,0,0x140f))
        self.assertEqual(self.frames[f.SURFACE],(0,790,1,0,0x140f))
        self.assertEqual(self.frames[f.CONFIG],(0,589,1,0,0x1412))
        self.assertEqual(self.frames[f.VISUAL],(0,885,2,0,0x030d))
        self.assertEqual(self.frames[f.PERIODIC],(0,1073,0,0,0x130f))
        self.assertEqual(self.frames[f.RESOLUTION],(0,1021,1,0,0x140f))

    def test_every_entry_byte_and_complete_return_tail_are_mandatory(self):
        for name,r in f.REGIONS.items():
            ins=list(Cs(CS_ARCH_X86,CS_MODE_32).disasm(self.codes[name],0))
            count={f.INTEGER:5,f.FLOATING:6,f.BILLBOARD:7,f.DOPPLER:6,f.QUAD:9,f.ELIMINATION:6,f.ATTACHED:12,f.BURST:6,f.SURFACE:6,f.CONFIG:21,f.VISUAL:5,f.PERIODIC:4,f.RESOLUTION:6}[name]
            offsets=set(range(r.prologue))
            for index,i in enumerate(ins):
                if i.mnemonic=='ret':offsets.update(range(ins[index+1-count].address,i.address+i.size))
            for offset in offsets:
                code=bytearray(self.codes[name]);code[offset]^=1
                with self.subTest(name=name,offset=offset),self.assertRaises(ValueError):
                    f.original_frame(name,bytes(code),0x400000+r.rva)
            for code in [self.codes[name][:-1],self.codes[name]+b'\x90',b'\xc3'+self.codes[name][1:]]:
                with self.assertRaises(ValueError):f.original_frame(name,code,0x400000+r.rva)

    def test_surface_requires_both_native_returns_and_rejects_extra_returns(self):
        name=f.SURFACE;r=f.REGIONS[name];code=self.codes[name]
        ins=list(Cs(CS_ARCH_X86,CS_MODE_32).disasm(code,0))
        returns=[i for i in ins if i.mnemonic=='ret']
        self.assertEqual([i.address+i.size for i in returns],[715,790])
        for i in returns:
            bad=bytearray(code);bad[i.address]=0x90
            with self.assertRaises(ValueError):f.original_frame(name,bytes(bad),0x400000+r.rva)
        i=ins[35];bad=bytearray(code);bad[i.address:i.address+i.size]=b'\xc3'+b'\x90'*(i.size-1)
        with self.assertRaises(ValueError):f.original_frame(name,bytes(bad),0x400000+r.rva)

    def test_binding_changes_only_qualified_compiler_debug_fields(self):
        raw=debug_fixture();bound=f.bind_frames(raw,self.frames)
        count=len(f.REGIONS);start=20+40*count;sym=start+26*count
        self.assertEqual(raw[:start],bound[:start]);self.assertEqual(raw[sym:],bound[sym:])
        allowed={start+26*i+j for i in range(count)for j in range(16)}
        self.assertTrue({i for i,(a,b)in enumerate(zip(raw,bound))if a!=b}<=allowed)
        self.assertEqual(Coff(raw).symbols,Coff(bound).symbols)
        self.assertEqual([s['relocations']for s in Coff(raw).sections],[s['relocations']for s in Coff(bound).sections])
        self.assertEqual([FPO.unpack(s['data'])for s in Coff(bound).sections],list(self.frames.values()))
        self.assertEqual(sum(a!=b for a,b in zip(raw,bound)),37)

    def test_visual_frame_cannot_claim_ebp_and_saved_ebp_frames_cannot_omit_it(self):
        self.assertFalse(self.frames[f.VISUAL][4] & 0x1000)
        for name in f.REGIONS:
            fields=list(self.frames[name]);fields[4]^=0x1000
            with self.subTest(name=name),self.assertRaises(ValueError):
                f.bind_frames(debug_fixture(),{**self.frames,name:tuple(fields)})

    def test_partial_foreign_and_changed_frames_or_placeholders_are_rejected(self):
        for frames in [{},{**self.frames,'foreign':self.frames[f.INTEGER]},
                       {**self.frames,f.FLOATING:(0,695,999,2,0x1411)}]:
            with self.assertRaises(ValueError):f.bind_frames(debug_fixture(),frames)
        for name,r in f.REGIONS.items():
            raw=debug_fixture({name:(0,r.size,1,r.arguments,0)})
            with self.assertRaises(ValueError):f.bind_frames(raw,self.frames)

    def test_scope_cannot_omit_a_particle_function(self):
        expected={(f.SOURCE,n):{}for n in f.REGIONS}
        self.assertFalse(f.require_scope({},{}));self.assertTrue(f.require_scope({f.SOURCE:{}},expected))
        for name in f.REGIONS:
            bad=dict(expected);bad.pop((f.SOURCE,name))
            with self.assertRaises(ValueError):f.require_scope({f.SOURCE:{}},bad)

    def test_source_verification_requires_complete_matches_and_native_frames(self):
        obj=NS(data=debug_fixture(),function=lambda name:(self.codes[name],[]))
        for state in ('different','blocked'):
            with patch.object(f,'compare_function',return_value=dict(state=state)):
                with self.assertRaisesRegex(ValueError,'complete matching'):f.verify_source(obj,self.original,{})
        with patch.object(f,'compare_function',return_value=dict(state='relocation_match')):
            self.assertEqual(f.verify_source(obj,self.original,{}),self.frames)
            for name,r in f.REGIONS.items():
                with self.assertRaises(ValueError):
                    f.verify_source(NS(data=debug_fixture({name:(0,r.size,1,r.arguments,0)}),function=obj.function),self.original,{})

    def test_linked_owner_and_all_original_frames_are_required(self):
        self.assertEqual(set(f.verify_linked(self.original,self.original,self.symbols)),set(f.REGIONS))
        for name in f.REGIONS:
            for fault in ('owner','function','missing'):
                symbols=deepcopy(self.symbols)
                if fault=='missing':symbols.pop(name)
                else:symbols[name][fault]='foreign.obj'if fault=='owner'else False
                with self.subTest(name=name,fault=fault),self.assertRaises(ValueError):
                    f.verify_linked(self.original,self.original,symbols)

    def test_changed_source_or_linked_native_fpo_fields_fail_closed(self):
        debug=next(d.struct for d in self.pe.DIRECTORY_ENTRY_DEBUG if d.struct.Type==3)
        rows=list(FPO.iter_unpack(self.original[debug.PointerToRawData:debug.PointerToRawData+debug.SizeOfData]))
        obj=NS(data=debug_fixture(),function=lambda name:(self.codes[name],[]))
        for name,r in f.REGIONS.items():
            index=next(i for i,row in enumerate(rows)if row[0]==r.rva);raw=bytearray(self.original)
            raw[debug.PointerToRawData+16*index+8]^=1
            with patch.object(f,'compare_function',return_value=dict(state='relocation_match')):
                with self.assertRaisesRegex(ValueError,'FPO'):f.verify_source(obj,bytes(raw),{})
            with self.assertRaisesRegex(ValueError,'Linked particle frame'):f.verify_linked(self.original,bytes(raw),self.symbols)
            with self.assertRaisesRegex(ValueError,'FPO'):f.verify_linked(bytes(raw),self.original,self.symbols)


if __name__=='__main__':unittest.main()
