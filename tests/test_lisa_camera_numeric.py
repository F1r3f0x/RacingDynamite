"""Fail closed on numeric backing,operand,or fresh-manifest damage."""
from pathlib import Path
import json
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import lisa_camera_numeric as camera
from matching_core import Coff,sha
from workflow import check_lisa_camera_numeric

def data_object():
    data=bytearray();symbols=[]
    for name,(_,payload)in camera.CELLS.items():symbols.append((name,len(data)));data+=payload
    strings=bytearray(bytes(4));table=bytearray()
    for name,value in symbols:
        at=len(strings);strings+=name.encode()+b'\0';table+=struct.pack('<IIIhHBB',0,at,value,1,0,2 if name in camera.PUBLIC_CELLS else 3,0)
    struct.pack_into('<I',strings,0,len(strings));header=struct.pack('<HHIIIHH',0x14c,1,0,60+len(data),len(symbols),0,0);section=b'.rdata\0\0'+struct.pack('<IIIIIIHHI',0,0,len(data),60,0,0,0,0,0x40000040)
    return Coff(bytes(header+section+data+table+strings))

class LisaCameraNumericTests(unittest.TestCase):
    def test_semantic_all_cells_and_relative_viewport(self):
        self.assertEqual(camera.compiled(data_object()),184)
        self.assertEqual(len(camera.CELLS[camera.SPAN][1]),96)
        self.assertEqual(struct.unpack_from('<f',camera.CELLS[camera.SPAN][1],72),(.5,))
    def test_changed_or_truncated_cells_rejected(self):
        for at in [0,7,8,15,16,71,72,75,76,79,80,87,88,91,92,95,96,103,104,111,112,119,128,143,151,160,167,175,183]:
            c=data_object();b=bytearray(c.sections[0]['data']);b[at]^=1;c.sections[0]['data']=bytes(b)
            with self.subTest(at=at),self.assertRaisesRegex(ValueError,'initializer'):camera.compiled(c)
        c=data_object();c.sections[0]['data']=c.sections[0]['data'][:-1];c.sections[0]['size']-=1
        with self.assertRaises(ValueError):camera.compiled(c)
    def test_storage_flags_and_class_required(self):
        for flags in [0xc0000040,0x60000040,0x40000060,0x400000c0]:
            c=data_object();c.sections[0]['flags']=flags
            with self.subTest(flags=flags),self.assertRaises(ValueError):camera.compiled(c)
        c=data_object();next(iter(c.symbols.values()))['storage']=3
        with self.assertRaisesRegex(ValueError,'public/source-private'):camera.compiled(c)
    def test_missing_duplicate_foreign_relocation_rejected(self):
        for kind in ['missing','duplicate','foreign','relocation','retired']:
            c=data_object();first=next(iter(c.symbols));s=c.symbols[first]
            if kind=='missing':del c.symbols[first]
            if kind=='duplicate':c.symbols[999]=dict(s)
            if kind=='foreign':c.symbols[999]=dict(s,name='_foreign',value=4)
            if kind=='retired':c.symbols[999]=dict(s,name='_s_lisaMipEstimateGrowth$old',value=120)
            if kind=='relocation':c.sections[0]['relocations']=[(4,camera.SPAN,6)]
            with self.subTest(kind=kind),self.assertRaises(ValueError):camera.compiled(c)
    def test_native_reference_order_addend_and_kind(self):
        def fn(name):
            v=camera.CONSUMERS[name];return b''.join((bytes.fromhex('dc0d' if a==80 else 'd80d') if name=='_Lisa_GenerateMipmaps' else bytes(2))+struct.pack('<I',a)for t,a in v),[(i*6+2,t,6)for i,(t,a)in enumerate(v)]
        self.assertEqual(camera.compiled_consumers(SimpleNamespace(function=fn)),58)
        for kind in ['addend','kind','target','order']:
            def bad(name):
                b,refs=fn(name);refs=list(refs)
                if name=='_Lisa_SetCameraViewport':
                    if kind=='addend':b=b[:2]+struct.pack('<I',4)+b[6:]
                    elif kind=='kind':refs[0]=(2,camera.SPAN,20)
                    elif kind=='target':refs[0]=(2,'_other',6)
                    else:refs[0],refs[1]=refs[1],refs[0]
                return b,refs
            with self.subTest(kind=kind),self.assertRaises(ValueError):camera.compiled_consumers(SimpleNamespace(function=bad))
    def test_mipmap_precision_and_whole_function_required(self):
        def fn(name):
            v=camera.CONSUMERS[name]
            return b''.join(bytes.fromhex('d80d')+struct.pack('<I',a)for t,a in v),[(i*6+2,t,6)for i,(t,a)in enumerate(v)]
        with self.assertRaisesRegex(ValueError,'precision'):
            camera.compiled_consumers(SimpleNamespace(function=fn))
        self.assertEqual(camera.ROOTS['_Lisa_GenerateMipmaps'],(0x47280,830))
    def test_gate_binds_actual_complete_manifest(self):
        with tempfile.TemporaryDirectory()as tmp:
            root=Path(tmp);tool=root/'tools/lisa_camera_numeric.py';tool.parent.mkdir();tool.write_text('adopted')
            with self.assertRaisesRegex(ValueError,'one complete build manifest'):check_lisa_camera_numeric(root,{'artifacts':{}})
            p=root/'build/matching/current/build.json';p.parent.mkdir(parents=True);p.write_text('{}');report={'artifacts':{p.relative_to(root).as_posix():sha(p.read_bytes())}}
            with patch('lisa_camera_numeric.validate',return_value=dict(initialized_bytes=184,native_references=58))as validate:check_lisa_camera_numeric(root,report);validate.assert_called_once_with(root,manifest_path=p)
            p.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError,'differs from comparison'):check_lisa_camera_numeric(root,report)
    def test_missing_adopted_recipe_rejected(self):
        with tempfile.TemporaryDirectory()as tmp:
            root=Path(tmp);p=root/'decomp/matching.json';p.parent.mkdir();p.write_text(json.dumps(dict(global_symbols={camera.SPAN:{}})))
            with self.assertRaisesRegex(ValueError,'recipe is missing'):check_lisa_camera_numeric(root,{'artifacts':{}})
    def test_unadopted_snapshot_supported(self):
        with tempfile.TemporaryDirectory()as tmp:check_lisa_camera_numeric(Path(tmp),{'artifacts':{}})
