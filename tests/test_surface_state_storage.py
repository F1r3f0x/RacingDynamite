"""Reject surface storage changes that break original writable field relationships."""
from pathlib import Path
import json
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from matching_core import Coff,sha
import surface_state_storage as surface
from workflow import check_surface_state


def data_object(flags=0xc0000040,wrong=None,gap=False,duplicate=False,legacy=False,foreign=False,reloc=False):
    data=bytearray(surface.render())
    if wrong is not None:data[wrong]^=0x80
    if gap:data[40:40]=bytes(4)
    symbols=[(surface.SYMBOL,0)]
    if duplicate:symbols.append(symbols[0])
    if legacy:symbols.append(('_g_nativeClipper',0))
    if foreign:symbols.append(('_foreign',8))
    names=bytearray(bytes(4));table=bytearray()
    for name,value in symbols:
        offset=len(names);names+=name.encode()+b'\0'
        table+=struct.pack('<IIIhHBB',0,offset,value,1,0,2,0)
    struct.pack_into('<I',names,0,len(names))
    refs=struct.pack('<IIH',0,0,6)if reloc else b''
    header=struct.pack('<HHIIIHH',0x14c,1,0,60+len(data)+len(refs),len(symbols),0,0)
    section=b'.data\0\0\0'+struct.pack('<IIIIIIHHI',0,0,len(data),60,60+len(data)if refs else 0,0,int(reloc),0,flags)
    return bytes(header+section+data+refs+table+names)


class SurfaceStateStorageTests(unittest.TestCase):
    def test_semantic_fields_and_adjacent_text(self):
        data=surface.compiled_span(Coff(data_object()))
        self.assertEqual(struct.unpack_from('<II',data),(0,8))
        self.assertEqual(data[8:40],b"Backbuffer couldn't be obtained\0")
        self.assertEqual(data[40:86],b'The maximum amount of backbuffers is exceeded\0')
        self.assertEqual(data[86:],bytes(2))
        self.assertEqual(len(data),88)

    def test_writable_initialized_noncode_storage_required(self):
        for flags in [0x40000040,0xe0000040,0xc0000060,0xc00000c0]:
            with self.subTest(flags=flags),self.assertRaises(ValueError):surface.compiled_span(Coff(data_object(flags=flags)))

    def test_all_fields_terminators_and_tail_bytes_checked(self):
        for offset in [0,4,8,39,40,85,86,87]:
            with self.subTest(offset=offset),self.assertRaisesRegex(ValueError,'initializer'):
                surface.compiled_span(Coff(data_object(wrong=offset)))

    def test_gap_cannot_be_trimmed(self):
        with self.assertRaisesRegex(ValueError,'relative layout'):surface.compiled_span(Coff(data_object(gap=True)))

    def test_missing_or_duplicate_owner_rejected(self):
        with self.assertRaisesRegex(ValueError,'ambiguous'):surface.compiled_span(Coff(data_object(duplicate=True)))
        c=Coff(data_object());c.symbols.clear()
        with self.assertRaisesRegex(ValueError,'Missing'):surface.compiled_span(c)

    def test_legacy_view_cannot_have_duplicate_storage(self):
        with self.assertRaisesRegex(ValueError,'separate backing'):surface.compiled_span(Coff(data_object(legacy=True)))

    def test_foreign_storage_and_pointer_initializer_rejected(self):
        for kwargs in [dict(foreign=True),dict(reloc=True)]:
            with self.subTest(kwargs=kwargs),self.assertRaises(ValueError):surface.compiled_span(Coff(data_object(**kwargs)))

    def test_span_cannot_extend_past_contribution(self):
        c=Coff(data_object());c.sections[0]['size']-=1;c.sections[0]['data']=c.sections[0]['data'][:-1]
        with self.assertRaisesRegex(ValueError,'exceeds'):surface.compiled_span(c)

    def test_exact_field_addends_required_including_differing_constructor(self):
        def consumer(name):
            values=surface.CONSUMERS[name]
            return b''.join(struct.pack('<I',v)for v in values),[(4*i,surface.SYMBOL,6)for i in range(len(values))]
        self.assertEqual(surface.compiled_consumers(SimpleNamespace(function=consumer)),11)
        for name in surface.CONSUMERS:
            def damaged(n):
                body,refs=consumer(n)
                return (struct.pack('<I',4),[(0,surface.SYMBOL,6)])if n==name else(body,refs)
            with self.subTest(name=name),self.assertRaises(ValueError):
                surface.compiled_consumers(SimpleNamespace(function=damaged))
        for symbol,kind in [(surface.SYMBOL,20),('_g_nativeClipper',6)]:
            def damaged(n):
                body,refs=consumer(n)
                return (body,[(o,symbol,kind)for o,_,_ in refs])if n=='_Gfx_SurfaceShutdownNative'else(body,refs)
            with self.subTest(symbol=symbol,kind=kind),self.assertRaises(ValueError):
                surface.compiled_consumers(SimpleNamespace(function=damaged))

    def test_gate_checks_actual_manifest_hash(self):
        with tempfile.TemporaryDirectory()as temp:
            root=Path(temp);tool=root/'tools/surface_state_storage.py';tool.parent.mkdir();tool.write_text('adopted')
            with self.assertRaisesRegex(ValueError,'one complete build manifest'):check_surface_state(root,{'artifacts':{}})
            path=root/'build/matching/current/build.json';path.parent.mkdir(parents=True);path.write_text('{}')
            report={'artifacts':{path.relative_to(root).as_posix():sha(path.read_bytes())}}
            with patch('surface_state_storage.validate',return_value=dict(initialized_bytes=88,native_references=11))as validate:
                check_surface_state(root,report);validate.assert_called_once_with(root,manifest_path=path)
            path.write_text('{"stale":true}')
            with self.assertRaisesRegex(ValueError,'manifest differs'):check_surface_state(root,report)

    def test_first_adoption_cannot_omit_recipe(self):
        with tempfile.TemporaryDirectory()as temp:
            root=Path(temp);config=root/'decomp/matching.json';config.parent.mkdir()
            config.write_text(json.dumps({'global_symbols':{surface.SYMBOL:{'va':surface.BASE_VA}}}))
            with self.assertRaisesRegex(ValueError,'recipe is missing'):check_surface_state(root,{'artifacts':{}})


if __name__=='__main__':unittest.main()
