"""Reject data/layout/relocation damage and stale scene path gate provenance."""
from pathlib import Path
import json
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import menu_scene_paths as debug
from matching_core import Coff,sha
from workflow import check_menu_scene_paths


def data_object(flags=0xc0000040,wrong=None,duplicate=False,foreign=False,reloc=False):
    data=bytearray(debug.render())
    if wrong is not None:data[wrong]^=0x80
    symbols=[(debug.SYMBOL,0)]
    if duplicate:symbols.append(symbols[0])
    if foreign:symbols.append(('_foreign',8))
    names=bytearray(bytes(4));table=bytearray()
    for name,value in symbols:
        offset=len(names);names+=name.encode()+b'\0';table+=struct.pack('<IIIhHBB',0,offset,value,1,0,2,0)
    struct.pack_into('<I',names,0,len(names));refs=struct.pack('<IIH',16,0,6)if reloc else b''
    header=struct.pack('<HHIIIHH',0x14c,1,0,60+len(data)+len(refs),len(symbols),0,0)
    section=b'.data\0\0\0'+struct.pack('<IIIIIIHHI',0,0,len(data),60,60+len(data)if refs else 0,0,int(reloc),0,flags)
    return bytes(header+section+data+refs+table+names)


class MenuScenePathTests(unittest.TestCase):
    def test_complete_strings_and_original_zero_alignment(self):
        data=debug.compiled_span(Coff(data_object()))
        self.assertEqual(len(data),134)
        self.assertEqual([data[o:o+4] for o in [26,54,82]], [b'\0\0ba']*3)
        self.assertEqual(data[107:109],b'\0b')
        self.assertEqual(data[-26:],b'baltazar\\data\\default.psq\0')

    def test_rejects_changed_field_or_incomplete_span(self):
        for offset in [0,25,26,27,28,53,54,55,56,81,82,83,84,106,107,108,133]:
            with self.subTest(offset=offset),self.assertRaisesRegex(ValueError,'initializer'):
                debug.compiled_span(Coff(data_object(wrong=offset)))
        c=Coff(data_object());c.sections[0]['data']=c.sections[0]['data'][:-1];c.sections[0]['size']-=1
        with self.assertRaises(ValueError):debug.compiled_span(c)

    def test_writable_initialized_noncode_required(self):
        for flags in [0x40000040,0xe0000040,0xc0000060,0xc00000c0]:
            with self.subTest(flags=flags),self.assertRaises(ValueError):debug.compiled_span(Coff(data_object(flags=flags)))

    def test_missing_duplicate_or_foreign_backing_rejected(self):
        for kwargs in [dict(duplicate=True),dict(foreign=True),dict(reloc=True)]:
            with self.subTest(kwargs=kwargs),self.assertRaises(ValueError):debug.compiled_span(Coff(data_object(**kwargs)))
        c=Coff(data_object());c.symbols.clear()
        with self.assertRaises(ValueError):debug.compiled_span(c)

    def test_actual_addends_and_relocation_kinds_required(self):
        def consumer(name):
            values=debug.CONSUMERS[debug.SOURCE][name];return b''.join(struct.pack('<I',v)for v in values),[(4*i,debug.SYMBOL,6)for i in range(len(values))]
        self.assertEqual(debug.compiled_consumers(SimpleNamespace(function=consumer)),10)
        for value,target,kind in [(84,debug.SYMBOL,6),(108,debug.SYMBOL,20),(108,'_otherHalf',6)]:
            def damaged(name):return (struct.pack('<I',value),[(0,target,kind)])if name=='_Menu_InitSceneResources'else consumer(name)
            with self.subTest(value=value,target=target,kind=kind),self.assertRaises(ValueError):debug.compiled_consumers(SimpleNamespace(function=damaged))

    def test_pooled_path_duplicate_is_rejected(self):
        c=Coff(data_object());debug.reject_duplicate_paths(c)
        first=next(iter(c.symbols.values()));first['name']=debug.POOLED[0]
        with self.assertRaisesRegex(ValueError,'Duplicate pooled scene path'):
            debug.reject_duplicate_paths(c)

    def test_gate_binds_actual_manifest_hash(self):
        with tempfile.TemporaryDirectory()as temp:
            root=Path(temp);tool=root/'tools/menu_scene_paths.py';tool.parent.mkdir();tool.write_text('adopted')
            with self.assertRaisesRegex(ValueError,'one complete build manifest'):check_menu_scene_paths(root,{'artifacts':{}})
            path=root/'build/matching/current/build.json';path.parent.mkdir(parents=True);path.write_text('{}')
            report={'artifacts':{path.relative_to(root).as_posix():sha(path.read_bytes())}}
            with patch('menu_scene_paths.validate',return_value=dict(initialized_bytes=134,native_references=10))as validate:
                check_menu_scene_paths(root,report);validate.assert_called_once_with(root,manifest_path=path)
            path.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError,'differs from comparison'):check_menu_scene_paths(root,report)

    def test_missing_adopted_recipe_fails_closed(self):
        with tempfile.TemporaryDirectory()as temp:
            root=Path(temp);config=root/'decomp/matching.json';config.parent.mkdir();config.write_text(json.dumps(dict(global_symbols={debug.SYMBOL:{}})))
            with self.assertRaisesRegex(ValueError,'recipe is missing'):check_menu_scene_paths(root,{'artifacts':{}})

    def test_unadopted_small_snapshot_still_supported(self):
        with tempfile.TemporaryDirectory()as temp:check_menu_scene_paths(Path(temp),{'artifacts':{}})
