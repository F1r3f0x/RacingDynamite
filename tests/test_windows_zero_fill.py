"""Shared data reservations must remain code-free, bounded and uniquely owned."""
import copy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from matching_core import Coff,sha
import windows_zero_fill as zero


def recipe():
    return dict(schema_version=1,target_sha256='a'*64,section='.data',region_rva=0x2000,
                tail_rva=0x2020,end_rva=0x2040,file_zero_bytes=32,zero_fill_bytes=32,
                region_bytes=64,anchor='_Ignition_ZeroFillRegion',tail_anchor='_Ignition_ZeroFillTail',
                aliases={'_slot':dict(rva=0x2008,evidence='proof.md',
                         declaration=dict(source='decomp/src/owner.c',text='extern unsigned char slot[4];')),
                         '_last':dict(rva=0x203f,evidence='proof.md',
                         declaration=dict(source='decomp/src/owner.c',text='extern unsigned char last;'))})


def source_object(payload,name='_Ignition_ZeroFillRegion',flags=0xc0000040,kind=0):
    encoded=name.encode()+b'\0';table=60+len(payload)
    return (struct.pack('<HHIIIHH',0x14c,1,0,table,1,0,0)+
            struct.pack('<8sIIIIIIHHI',b'.ignzero',0,0,len(payload),60,0,0,0,0,flags)+payload+
            struct.pack('<IIIhHBB',0,4,0,1,kind,2,0)+struct.pack('<I',4+len(encoded))+encoded)


class WindowsZeroFillTests(unittest.TestCase):
    def test_independent_coff_view_preserves_file_and_virtual_spans(self):
        r=recipe();raw=zero.render(r);c=Coff(raw)
        self.assertEqual(c.sections[0]['data'],bytes(32))
        self.assertEqual(c.sections[1]['data'],b'')
        self.assertEqual([s['size']for s in c.sections],[32,32])
        self.assertTrue(c.sections[1]['flags']&0x80)
        self.assertFalse(any(s['flags']&0x20 for s in c.sections))
        symbols={s['name']:(s['section'],s['value'])for s in c.symbols.values()}
        self.assertEqual(symbols['_slot'],(1,8));self.assertEqual(symbols['_last'],(2,31))
        self.assertEqual(symbols['_Ignition_ZeroFillTail'],(2,0))
        self.assertEqual(zero.validate_object(raw,r)['runtime_code_bytes'],0)
    def test_render_is_deterministic_and_order_independent(self):
        r=recipe();s=copy.deepcopy(r);s['aliases']=dict(reversed(list(s['aliases'].items())))
        self.assertEqual(zero.render(r),zero.render(s))
    def test_unknown_allocation_extents_are_not_required(self):
        self.assertNotIn('size',recipe()['aliases']['_slot'])
        self.assertEqual(zero.validate_object(zero.render(recipe()),recipe())['logical_region_bytes'],64)
    def test_label_outside_reservation_rejected(self):
        for value in[0x1fff,0x2040,-1,True]:
            r=recipe();r['aliases']['_slot']['rva']=value
            with self.subTest(value=value),self.assertRaises(ValueError):zero.render(r)
    def test_wrong_span_or_alignment_rejected(self):
        for key in['region_rva','tail_rva','end_rva','file_zero_bytes','zero_fill_bytes','region_bytes']:
            r=recipe();r[key]+=1
            with self.subTest(key=key),self.assertRaises(ValueError):zero.render(r)
    def test_absolute_or_function_labels_cannot_replace_data(self):
        raw=bytearray(zero.render(recipe()));table=struct.unpack_from('<I',raw,8)[0]
        for offset,value in[(12,struct.pack('<h',-1)),(14,struct.pack('<H',32))]:
            b=bytearray(raw);b[table+offset:table+offset+len(value)]=value
            with self.subTest(offset=offset),self.assertRaises(ValueError):zero.validate_object(bytes(b),recipe())
    def test_code_permissions_and_stored_tail_rejected(self):
        raw=bytearray(zero.render(recipe()))
        # The second section cannot gain code flags or a stored-payload pointer.
        for offset,value in[(96,struct.pack('<I',zero.UNINITIALIZED|32)),(80,struct.pack('<I',100))]:
            b=bytearray(raw);b[offset:offset+4]=value
            with self.subTest(offset=offset),self.assertRaises(ValueError):zero.validate_object(bytes(b),recipe())
    def test_nonzero_prefix_or_extra_bytes_rejected(self):
        raw=zero.render(recipe());b=bytearray(raw);b[100]=1
        for value in[bytes(b),raw+b'\0']:
            with self.assertRaises(ValueError):zero.validate_object(value,recipe())
    def test_duplicate_anchor_and_initialized_extern_rejected(self):
        for change in['anchor','initializer','declaration_name']:
            r=recipe()
            if change=='anchor':r['tail_anchor']=r['anchor']
            elif change=='initializer':r['aliases']['_slot']['declaration']['text']='extern unsigned char slot[4] = {0};'
            else:r['aliases']['_slot']['declaration']['text']='extern unsigned char other[4];'
            with self.subTest(change=change),self.assertRaises(ValueError):zero.render(r)
    def test_complete_numeric_source_initializer(self):
        self.assertEqual(zero.source_initializer(source_object(bytes(64)),recipe())['numeric_initializer_bytes'],64)
    def test_source_code_or_nonzero_or_wrong_extent_rejected(self):
        for raw in[source_object(bytes(63)),source_object(bytes(63)+b'\1'),
                    source_object(bytes(64),flags=0xc0000060),source_object(bytes(64),kind=32),
                    source_object(bytes(64),name='_replacement')]:
            with self.subTest(hash=sha(raw)),self.assertRaises(ValueError):zero.source_initializer(raw,recipe())
    def test_duplicate_source_storage_is_rejected(self):
        with tempfile.TemporaryDirectory()as tmp:
            root=Path(tmp);(root/'decomp').mkdir();(root/'build/matching/test').mkdir(parents=True)
            (root/'decomp/toolchain.lock.json').write_text('lock')
            (root/'decomp/matching.json').write_text(json.dumps({'global_symbols':{'_slot':{'va':0x402008}}}))
            raw=source_object(bytes(4),name='_slot');p=root/'build/matching/test/owner.obj';p.write_bytes(raw)
            m=dict(inputs={},toolchain_lock=sha(b'lock'),objects={'decomp/src/owner.c':dict(
                object='build/matching/test/owner.obj',sha256=sha(raw),exit_code=0)})
            mp=p.with_name('build.json');mp.write_text(json.dumps(m))
            with patch('windows_zero_fill.input_hashes',return_value={}),\
                 patch('windows_zero_fill.inventory',return_value=[dict(source_path='decomp/src/owner.c',analysis_stage='reconstructed')]),\
                 patch('windows_zero_fill.load_target',return_value=({'image_base':'0x400000'},b'')):
                with self.assertRaisesRegex(ValueError,'Duplicated source backing'):
                    zero.validate_consumers(mp,recipe(),root)
    def test_existing_manifest_closure_is_required(self):
        with tempfile.TemporaryDirectory()as tmp:
            root=Path(tmp);p=root/'manifest.json';p.write_text(json.dumps(dict(inputs={},objects={})))
            with patch('windows_zero_fill.input_hashes',return_value={'fresh':'x'}),\
                 patch('windows_zero_fill.inventory',return_value=[]):
                with self.assertRaisesRegex(ValueError,'every fresh complete code owner'):
                    zero.validate_consumers(p,recipe(),root)


if __name__=='__main__':unittest.main()
