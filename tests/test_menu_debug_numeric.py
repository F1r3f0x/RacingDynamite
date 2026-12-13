"""Reject data/layout/relocation damage and stale debug-data gate provenance."""
from pathlib import Path
import json
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import menu_debug_numeric as debug
from matching_core import Coff,sha
from workflow import check_menu_debug_numeric


def data_object(flags=0x40000040,wrong=None,duplicate=False,foreign=False,reloc=False):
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
    section=b'.rdata\0\0'+struct.pack('<IIIIIIHHI',0,0,len(data),60,60+len(data)if refs else 0,0,int(reloc),0,flags)
    return bytes(header+section+data+refs+table+names)


def consumer_object():
    root='_Menu_DrawDebugCrosshair';radar='_Menu_DrawDebugTrackRadar'
    values=debug.CONSUMERS[radar]
    data=debug.render()+struct.pack('<d',0.5)
    sections=[dict(flags=0x40000040,size=len(data),data=data,relocations=[]),
              dict(flags=0x60000020,size=61,data=bytes(61),relocations=[(23,debug.HALF_SYMBOL,6)]),
              dict(flags=0x60000020,size=4*len(values),data=b''.join(struct.pack('<I',v)for v in values),
                   relocations=[(4*i,debug.SYMBOL,6)for i in range(len(values))])]
    symbols={i:dict(name=n,value=v,section=s,type=t,storage=k)
             for i,(n,v,s,t,k)in enumerate([(debug.SYMBOL,0,1,0,2),(debug.HALF_SYMBOL,32,1,0,3),
                                            (root,0,2,0x20,2),(radar,0,3,0x20,2)])}
    coff=SimpleNamespace(sections=sections,symbols=symbols)
    positions={root:1,radar:2}
    coff.function=lambda name:(coff.sections[positions[name]]['data'],coff.sections[positions[name]]['relocations'])
    return coff


class MenuDebugNumericTests(unittest.TestCase):
    def test_complete_numeric_span_uses_semantic_values(self):
        self.assertEqual(struct.unpack('<4d',debug.compiled_span(Coff(data_object()))),(2.0**-4,100.0,160.0,2.0**-1))

    def test_rejects_changed_field_or_incomplete_span(self):
        for offset in [0,7,8,15,16,23,24,31]:
            with self.subTest(offset=offset),self.assertRaisesRegex(ValueError,'initializer'):
                debug.compiled_span(Coff(data_object(wrong=offset)))
        c=Coff(data_object());c.sections[0]['data']=c.sections[0]['data'][:-1];c.sections[0]['size']-=1
        with self.assertRaises(ValueError):debug.compiled_span(c)

    def test_readonly_initialized_noncode_required(self):
        for flags in [0xc0000040,0x60000040,0x40000060,0x400000c0]:
            with self.subTest(flags=flags),self.assertRaises(ValueError):debug.compiled_span(Coff(data_object(flags=flags)))

    def test_missing_duplicate_or_foreign_backing_rejected(self):
        for kwargs in [dict(duplicate=True),dict(foreign=True),dict(reloc=True)]:
            with self.subTest(kwargs=kwargs),self.assertRaises(ValueError):debug.compiled_span(Coff(data_object(**kwargs)))
        c=Coff(data_object());c.symbols.clear()
        with self.assertRaises(ValueError):debug.compiled_span(c)

    def test_actual_addends_and_relocation_kinds_required(self):
        self.assertEqual(debug.compiled_consumers(consumer_object()),9)
        for value,target,kind in [(24,debug.HALF_SYMBOL,6),(0,debug.HALF_SYMBOL,20),
                                   (0,'_otherHalf',6),(0,debug.SYMBOL,6),(24,debug.SYMBOL,6)]:
            c=consumer_object();data=bytearray(c.sections[1]['data']);struct.pack_into('<I',data,23,value)
            c.sections[1]['data']=bytes(data);c.sections[1]['relocations']=[(23,target,kind)]
            with self.subTest(value=value,target=target,kind=kind),self.assertRaises(ValueError):debug.compiled_consumers(c)
        for value,target,kind in [(24,debug.SYMBOL,6),(0,debug.SYMBOL,20),(0,'_otherSpan',6)]:
            c=consumer_object();data=bytearray(c.sections[2]['data']);struct.pack_into('<I',data,0,value)
            c.sections[2]['data']=bytes(data);c.sections[2]['relocations'][0]=(0,target,kind)
            with self.subTest(radar=(value,target,kind)),self.assertRaises(ValueError):debug.compiled_consumers(c)

    def test_literal_requires_complete_readonly_numeric_backing(self):
        self.assertEqual(debug.compiled_half(consumer_object()),struct.pack('<d',0.5))
        for offset in range(32,40):
            c=consumer_object();data=bytearray(c.sections[0]['data']);data[offset]^=0x80;c.sections[0]['data']=bytes(data)
            with self.subTest(offset=offset),self.assertRaises(ValueError):debug.compiled_consumers(c)
        for flags in [0xc0000040,0x60000040,0x40000060,0x400000c0]:
            c=consumer_object();c.sections[0]['flags']=flags
            with self.subTest(flags=flags),self.assertRaises(ValueError):debug.compiled_consumers(c)
        c=consumer_object();c.sections[0]['data']=c.sections[0]['data'][:-1];c.sections[0]['size']-=1
        with self.assertRaises(ValueError):debug.compiled_consumers(c)

    def test_literal_identity_and_foreign_storage_rejected(self):
        for field,value in [('storage',2),('type',0x20),('section',0),('value',-1),('value',40)]:
            c=consumer_object();c.symbols[1][field]=value
            with self.subTest(field=field,value=value),self.assertRaises(ValueError):debug.compiled_consumers(c)
        for name,value in [(debug.HALF_SYMBOL,32),('_foreign',32),('_foreign',36)]:
            c=consumer_object();c.symbols[4]=dict(name=name,value=value,section=1,type=0,storage=3)
            with self.subTest(name=name,value=value),self.assertRaises(ValueError):debug.compiled_consumers(c)
        c=consumer_object();del c.symbols[1]
        with self.assertRaises(ValueError):debug.compiled_consumers(c)
        c=consumer_object();c.sections[0]['relocations']=[(32,'_pointer',6)]
        with self.assertRaises(ValueError):debug.compiled_consumers(c)

    def test_literal_must_have_only_the_original_root_operand(self):
        for offset in [0,22,24]:
            c=consumer_object();c.sections[1]['relocations']=[(offset,debug.HALF_SYMBOL,6)]
            with self.subTest(offset=offset),self.assertRaises(ValueError):debug.compiled_consumers(c)
        c=consumer_object();c.sections[1]['relocations'].append((30,debug.HALF_SYMBOL,6))
        with self.assertRaises(ValueError):debug.compiled_consumers(c)
        c=consumer_object();c.sections[2]['relocations'].append((28,debug.HALF_SYMBOL,6))
        with self.assertRaises(ValueError):debug.compiled_consumers(c)
        c=consumer_object();c.sections[1]['data']=bytes(60)
        with self.assertRaises(ValueError):debug.compiled_consumers(c)
        c=consumer_object();c.symbols[4]=dict(c.symbols[2])
        with self.assertRaises(ValueError):debug.compiled_consumers(c)

    def test_gate_binds_actual_manifest_hash(self):
        with tempfile.TemporaryDirectory()as temp:
            root=Path(temp);tool=root/'tools/menu_debug_numeric.py';tool.parent.mkdir();tool.write_text('adopted')
            with self.assertRaisesRegex(ValueError,'one complete build manifest'):check_menu_debug_numeric(root,{'artifacts':{}})
            path=root/'build/matching/current/build.json';path.parent.mkdir(parents=True);path.write_text('{}')
            report={'artifacts':{path.relative_to(root).as_posix():sha(path.read_bytes())}}
            with patch('menu_debug_numeric.validate',return_value=dict(initialized_bytes=32,native_references=9))as validate:
                check_menu_debug_numeric(root,report);validate.assert_called_once_with(root,manifest_path=path)
            path.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError,'differs from comparison'):check_menu_debug_numeric(root,report)

    def test_missing_adopted_recipe_fails_closed(self):
        with tempfile.TemporaryDirectory()as temp:
            root=Path(temp);config=root/'decomp/matching.json';config.parent.mkdir();config.write_text(json.dumps(dict(global_symbols={debug.SYMBOL:{}})))
            with self.assertRaisesRegex(ValueError,'recipe is missing'):check_menu_debug_numeric(root,{'artifacts':{}})

    def test_unadopted_small_snapshot_still_supported(self):
        with tempfile.TemporaryDirectory()as temp:check_menu_debug_numeric(Path(temp),{'artifacts':{}})
