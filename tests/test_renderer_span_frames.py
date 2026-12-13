"""Native span frames: use fresh complete-owner code and corrupt only test inputs."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

import pefile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from matching_build import ROOT,build
from matching_core import Coff
import renderer_state as spans
from verify_matching import address_correspondences
from windows_debug import FPO,compiler_frame_offset,debug_overlay
from windows_tracking import inventory,load_target


class RendererSpanFrameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        target,cls.original=load_target()
        manifest=json.loads(build(ROOT,['decomp/src/renderer.c']).read_text())
        item=manifest['objects']['decomp/src/renderer.c']
        if item['exit_code']:
            raise AssertionError(Path(item['log']).read_text(errors='replace'))
        cls.raw=Path(item['object']).read_bytes();cls.coff=Coff(cls.raw)
        config=json.loads((ROOT/'decomp/matching.json').read_text())
        cls.addresses=address_correspondences(ROOT,target,inventory(),config['global_symbols'])
        cls.image=pefile.PE(data=cls.original)
        cls.native_rows=list(FPO.iter_unpack(debug_overlay(cls.original)[2]))
        cls.fpo_offset=cls.image.DIRECTORY_ENTRY_DEBUG[1].struct.PointerToRawData
        # Original image is a metadata oracle here, never a source-built image claim.
        cls.symbols={name:dict(address=cls.image.OPTIONAL_HEADER.ImageBase+rva,
                              owner='renderer.obj',function=True)
                     for name,(rva,_)in spans.SPAN_BRIDGE_FRAMES.items()}

    def source(self,data=None):
        return spans.verify_span_bridge_frames(Coff(data if data is not None else self.raw),self.original,self.addresses)

    def changed_native_frame(self,name,mode):
        rva,frame=spans.SPAN_BRIDGE_FRAMES[name]
        index=next(i for i,row in enumerate(self.native_rows)if row[0]==rva)
        data=bytearray(self.original)
        if mode=='old':struct.pack_into('<H',data,self.fpo_offset+index*16+14,0)
        elif mode=='missing':FPO.pack_into(data,self.fpo_offset+index*16,rva+frame[1],1,0,0,0)
        else:
            other=next(i for i,row in enumerate(self.native_rows)if row[0]not in {v[0]for v in spans.SPAN_BRIDGE_FRAMES.values()})
            FPO.pack_into(data,self.fpo_offset+other*16,rva-1,2,0,0,0)
        return bytes(data)

    def test_fresh_complete_owner_emits_all_six_natural_native_frames(self):
        result=self.source()
        self.assertEqual((result['functions'],result['native_bytes']),(6,164))
        self.assertEqual({r['symbol']:r['compiler_frame']for r in result['frames']},
                         {name:list(frame)for name,(_,frame)in spans.SPAN_BRIDGE_FRAMES.items()})

    def test_old_placeholders_and_changed_frame_fields_are_rejected(self):
        for name,(_,frame)in spans.SPAN_BRIDGE_FRAMES.items():
            at=compiler_frame_offset(self.raw,name,frame)
            faults=((4,0),)
            if name=='_Gfx_SetWorkspaceATriangleSpanState':
                faults+=((0,1),(1,frame[1]-1),(2,1),(3,frame[3]+1),(4,frame[4]^1))
            for column,value in faults:
                data=bytearray(self.raw);fields=list(frame);fields[column]=value;FPO.pack_into(data,at,*fields)
                with self.subTest(symbol=name,column=column,value=value),self.assertRaises(ValueError):self.source(data)

    def test_complete_source_body_and_extent_are_required(self):
        for name in spans.SPAN_BRIDGE_FRAMES:
            symbol=next(s for s in self.coff.symbols.values()if s['name']==name)
            header=20+40*(symbol['section']-1)
            pointer,=struct.unpack_from('<I',self.raw,header+20)
            changed=bytearray(self.raw);changed[pointer]^=1
            with self.subTest(symbol=name,fault='instruction'),self.assertRaisesRegex(ValueError,'complete matching'):self.source(changed)
            changed=bytearray(self.raw);size,=struct.unpack_from('<I',changed,header+16)
            struct.pack_into('<I',changed,header+16,size-1)
            with self.subTest(symbol=name,fault='extent'),self.assertRaises(ValueError):self.source(changed)

    def test_missing_removed_misrelocated_and_duplicate_compiler_records_fail(self):
        for name in spans.SPAN_BRIDGE_FRAMES:
            selected=[(i,s)for i,s in enumerate(self.coff.sections)if self.coff.take(20+40*i,8)==b'.debug$F'and s['relocations']==[(0,name,7)]]
            self.assertEqual(len(selected),1);i,section=selected[0];header=20+40*i
            for fault in ('missing','removed','relocation','duplicate'):
                data=bytearray(self.raw)
                if fault=='missing':data[header:header+8]=b'.debug$X'
                elif fault=='removed':struct.pack_into('<I',data,header+36,section['flags']|0x800)
                elif fault=='relocation':
                    at,=struct.unpack_from('<I',data,header+24);struct.pack_into('<H',data,at+8,6)
                else:
                    other=next(j for j,s in enumerate(self.coff.sections)if j!=i and self.coff.take(20+40*j,8)==b'.debug$F')
                    at,=struct.unpack_from('<I',data,20+40*other+24)
                    symbol_index=next(k for k,s in self.coff.symbols.items()if s['name']==name)
                    struct.pack_into('<I',data,at+4,symbol_index)
                with self.subTest(symbol=name,fault=fault),self.assertRaises(ValueError):self.source(data)

    def test_original_frame_fields_presence_and_overlap_are_required(self):
        for name in spans.SPAN_BRIDGE_FRAMES:
            for fault in ('old','missing','overlap'):
                changed=self.changed_native_frame(name,fault)
                with self.subTest(symbol=name,fault=fault),self.assertRaisesRegex(ValueError,'Original'):
                    spans.verify_span_bridge_frames(self.coff,changed,self.addresses)

    def test_linked_frames_require_real_renderer_functions_and_executable_extents(self):
        result=spans.verify_linked_span_bridge_frames(self.original,self.original,self.symbols)
        self.assertEqual((result['functions'],result['native_bytes']),(6,164))
        for name in self.symbols:
            for fault in ('missing','owner','data','offset','nonexecutable'):
                symbols=deepcopy(self.symbols)
                if fault=='missing':del symbols[name]
                elif fault=='owner':symbols[name]['owner']='lisa3d.obj'
                elif fault=='data':symbols[name]['function']=False
                elif fault=='offset':symbols[name]['address']+=1
                else:
                    section=next(s for s in self.image.sections if not s.Characteristics&0x20000000)
                    symbols[name]['address']=self.image.OPTIONAL_HEADER.ImageBase+section.VirtualAddress
                with self.subTest(symbol=name,fault=fault),self.assertRaises(ValueError):
                    spans.verify_linked_span_bridge_frames(self.original,self.original,symbols)

    def test_linked_old_missing_and_overlapping_records_are_rejected(self):
        for name in spans.SPAN_BRIDGE_FRAMES:
            for fault in ('old','missing','overlap'):
                with self.subTest(symbol=name,fault=fault),self.assertRaisesRegex(ValueError,'Linked'):
                    spans.verify_linked_span_bridge_frames(self.original,self.changed_native_frame(name,fault),self.symbols)

    def test_frame_evidence_cannot_disappear(self):
        with tempfile.TemporaryDirectory()as directory:
            root=Path(directory)
            with self.assertRaisesRegex(ValueError,'evidence is missing'):
                spans.verify_span_bridge_frames(self.coff,self.original,self.addresses,root)
            with self.assertRaisesRegex(ValueError,'evidence is missing'):
                spans.verify_linked_span_bridge_frames(self.original,self.original,self.symbols,root)


if __name__=='__main__':unittest.main()
