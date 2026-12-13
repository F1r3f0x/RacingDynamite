"""Reject data/layout/relocation damage and stale LISA path gate provenance."""
from pathlib import Path
import json
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import lisa_lookup_storage as debug
from matching_core import Coff,sha
from workflow import check_lisa_lookup_storage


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


class LisaLookupStorageTests(unittest.TestCase):
    def test_complete_strings_and_original_zero_alignment(self):
        data=debug.compiled_span(Coff(data_object()))
        self.assertEqual(data[:4],b'wb\0\0')
        self.assertEqual(data[4:12],b'.tab\0\0\0\0')
        self.assertEqual(data[12:20],b'conv\0\0\0\0')
        self.assertEqual(data[20:],b'.\\levels\\\0\0\0')

    def test_rejects_changed_field_or_incomplete_span(self):
        for offset in [0,7,8,15,16,23,24,31]:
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
        self.assertEqual(debug.compiled_consumers(SimpleNamespace(function=consumer)),4)
        for value,target,kind in [(0,debug.SYMBOL,6),(24,debug.SYMBOL,20),(24,'_otherHalf',6)]:
            def damaged(name):return (struct.pack('<I',value),[(0,target,kind)])if name=='_Lisa_LoadOrCreateShadingTable'else consumer(name)
            with self.subTest(value=value,target=target,kind=kind),self.assertRaises(ValueError):debug.compiled_consumers(SimpleNamespace(function=damaged))

    def test_shared_file_and_log_consumers_keep_zero_addends(self):
        for source,count in [('decomp/src/file.c',1),('decomp/src/log.c',2)]:
            def consumer(name):return bytes(4),[(0,debug.SYMBOL,6)]
            self.assertEqual(debug.compiled_consumers(SimpleNamespace(function=consumer),source),count)
            def wrong(name):return struct.pack('<I',4),[(0,debug.SYMBOL,6)]
            with self.assertRaises(ValueError):debug.compiled_consumers(SimpleNamespace(function=wrong),source)

    def test_pooled_write_mode_duplicate_is_rejected(self):
        c=Coff(data_object());debug.reject_duplicate_write_mode(c)
        first=next(iter(c.symbols.values()));first['name']=debug.WRITE_LITERAL
        with self.assertRaisesRegex(ValueError,'Duplicate pooled write-mode'):
            debug.reject_duplicate_write_mode(c)

    def test_gate_binds_actual_manifest_hash(self):
        with tempfile.TemporaryDirectory()as temp:
            root=Path(temp);tool=root/'tools/lisa_lookup_storage.py';tool.parent.mkdir();tool.write_text('adopted')
            with self.assertRaisesRegex(ValueError,'one complete build manifest'):check_lisa_lookup_storage(root,{'artifacts':{}})
            path=root/'build/matching/current/build.json';path.parent.mkdir(parents=True);path.write_text('{}')
            report={'artifacts':{path.relative_to(root).as_posix():sha(path.read_bytes())}}
            with patch('lisa_lookup_storage.validate',return_value=dict(initialized_bytes=32,native_references=7))as validate:
                check_lisa_lookup_storage(root,report);validate.assert_called_once_with(root,manifest_path=path)
            path.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError,'differs from comparison'):check_lisa_lookup_storage(root,report)

    def test_missing_adopted_recipe_fails_closed(self):
        with tempfile.TemporaryDirectory()as temp:
            root=Path(temp);config=root/'decomp/matching.json';config.parent.mkdir();config.write_text(json.dumps(dict(global_symbols={debug.SYMBOL:{}})))
            with self.assertRaisesRegex(ValueError,'recipe is missing'):check_lisa_lookup_storage(root,{'artifacts':{}})

    def test_unadopted_small_snapshot_still_supported(self):
        with tempfile.TemporaryDirectory()as temp:check_lisa_lookup_storage(Path(temp),{'artifacts':{}})
