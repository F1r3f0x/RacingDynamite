"""Reject layout damage that would change backward signature comparison."""
from pathlib import Path
import json
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from matching_core import Coff, sha
import font_state_storage as font
from workflow import check_font_state


def data_object(flags=0xc0000040, wrong=None, gap=False, duplicate=False, legacy=False, foreign=False, reloc=False):
    data=bytearray(font.VERSION + font.render())
    if wrong is not None:data[len(font.VERSION)+wrong]^=0x80
    if gap:data[28:28]=bytes(4)
    symbols=[(name, len(font.VERSION)+offset) for name, offset in font.BACKINGS.items()]
    if duplicate:symbols.append(symbols[0])
    if legacy:symbols.append(('_g_fontFileSignature',28))
    if foreign:symbols.append(('_foreign',8))
    names=bytearray(bytes(4));table=bytearray()
    for name,value in symbols:
        offset=len(names);names+=name.encode()+b'\0'
        table+=struct.pack('<IIIhHBB',0,offset,value,1,0,2,0)
    struct.pack_into('<I',names,0,len(names))
    refs=struct.pack('<IIH',16,0,6)if reloc else b''
    header=struct.pack('<HHIIIHH',0x14c,1,0,60+len(data)+len(refs),len(symbols),0,0)
    section=b'.data\0\0\0'+struct.pack('<IIIIIIHHI',0,0,len(data),60,60+len(data)if refs else 0,0,int(reloc),0,flags)
    return bytes(header+section+data+refs+table+names)


class FontStateStorageTests(unittest.TestCase):
    def test_backward_prefix_includes_context_and_alignment_byte(self):
        data=font.compiled_span(Coff(data_object()))
        self.assertEqual(data[4:15],b'fontExit()\0')
        self.assertEqual(data[13:17],b')\0\0L')
        self.assertEqual(len(data),20)

    def test_version_and_terminator_adjoin_the_flag(self):
        for byte in range(len(font.VERSION)):
            with self.subTest(byte=byte), self.assertRaisesRegex(ValueError, 'initializer'):
                font.compiled_span(Coff(data_object(wrong=byte-len(font.VERSION))))

    def test_writable_initialized_noncode_storage_required(self):
        for flags in [0x40000040,0xe0000040,0xc0000060,0xc00000c0]:
            with self.subTest(flags=flags),self.assertRaises(ValueError):font.compiled_span(Coff(data_object(flags=flags)))

    def test_signature_alone_cannot_hide_changed_backward_prefix(self):
        for offset in [0,4,13,14,15,16,19]:
            with self.subTest(offset=offset),self.assertRaisesRegex(ValueError,'initializer'):
                font.compiled_span(Coff(data_object(wrong=offset)))

    def test_alignment_gap_cannot_be_trimmed(self):
        with self.assertRaisesRegex(ValueError,'relative layout'):font.compiled_span(Coff(data_object(gap=True)))

    def test_missing_or_duplicate_owner_rejected(self):
        with self.assertRaisesRegex(ValueError,'ambiguous'):font.compiled_span(Coff(data_object(duplicate=True)))
        c=Coff(data_object());c.symbols.clear()
        with self.assertRaisesRegex(ValueError,'Missing'):font.compiled_span(c)

    def test_legacy_view_cannot_have_duplicate_storage(self):
        with self.assertRaisesRegex(ValueError,'separate backing'):font.compiled_span(Coff(data_object(legacy=True)))

    def test_foreign_storage_and_pointer_initializer_rejected(self):
        for kwargs in [dict(foreign=True),dict(reloc=True)]:
            with self.subTest(kwargs=kwargs),self.assertRaises(ValueError):font.compiled_span(Coff(data_object(**kwargs)))

    def test_exact_consumer_addends_required(self):
        def consumer(name):
            values=font.CONSUMERS[name]
            return (b''.join(struct.pack('<I', v-4 if v else 0) for v in values),
                    [(4*i, '_g_fontStrings' if v else font.SYMBOL, 6) for i,v in enumerate(values)])
        self.assertEqual(font.compiled_consumers(SimpleNamespace(function=consumer)),7)
        for value,target,kind in [(0,font.SYMBOL,6),(16,font.SYMBOL,20),(16,'_g_fontFileSignature',6)]:
            def damaged(name):
                body,refs=consumer(name)
                return (struct.pack('<I',value),[(0,target,kind)])if name=='_Font_Parse'else(body,refs)
            with self.subTest(value=value,target=target,kind=kind),self.assertRaises(ValueError):
                font.compiled_consumers(SimpleNamespace(function=damaged))

    def test_gate_checks_actual_manifest_hash(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp);tool=root/'tools/font_state_storage.py';tool.parent.mkdir();tool.write_text('adopted')
            with self.assertRaisesRegex(ValueError,'one complete build manifest'):check_font_state(root,{'artifacts':{}})
            path=root/'build/matching/current/build.json';path.parent.mkdir(parents=True);path.write_text('{}')
            report={'artifacts':{path.relative_to(root).as_posix():sha(path.read_bytes())}}
            with patch('font_state_storage.validate',return_value=dict(initialized_bytes=20,native_references=7))as validate:
                check_font_state(root,report);validate.assert_called_once_with(root,manifest_path=path)
            path.write_text('{"stale":true}')
            with self.assertRaisesRegex(ValueError,'manifest differs'):check_font_state(root,report)

    def test_first_adoption_cannot_omit_required_recipe(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp);config=root/'decomp/matching.json';config.parent.mkdir()
            for name, address in [(n, font.BASE_VA+off) for n, off in font.BACKINGS.items()] + [('_g_fontSystemData', font.BASE_VA)]:
                config.write_text(json.dumps({'global_symbols': {name: {'va': address}}}))
                with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'recipe is missing'):
                    check_font_state(root, {'artifacts': {}})


if __name__=='__main__':unittest.main()
