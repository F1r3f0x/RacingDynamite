"""Initialized renderer backing must preserve authenticated offsets without code."""
import copy
import json
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from matching_core import Coff,sha
import renderer_state as state
from test_windows_zero_fill import source_object


def recipe():
    return dict(schema_version=1,target_sha256=sha(b'target'),section='.data',region_rva=0x2000,
                end_rva=0x2040,region_bytes=64,anchor='_Ignition_RendererInitializedState',
                aliases={'_slot':dict(rva=0x2008,bytes=4,operand_rva=0x1000,evidence='proof.md',
                         declaration=dict(source='decomp/src/owner.c',text='extern unsigned int slot;'))})


def producer(payload=bytes(64),**kwargs):
    return source_object(payload,name=kwargs.pop('name','_Ignition_RendererInitializedState'),
                         **kwargs).replace(b'.ignzero',b'.ignrend')


class RendererStateTests(unittest.TestCase):
    def test_linked_region_preserves_file_backing_and_view_offsets(self):
        r = recipe()
        section = SimpleNamespace(Name=b'.data', Characteristics=0xc0000040,
                                  VirtualAddress=0x5000, Misc_VirtualSize=64, SizeOfRawData=64)
        pe = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000),
                             get_section_by_rva=lambda unused: section,
                             get_data=lambda start, size: bytes(size))
        symbols = {n: dict(owner='renderer_state.obj', function=False, segment=3,
                           address=0x405000+offset) for n, offset in state.labels(r)}
        with patch('renderer_state.pefile.PE', return_value=pe):
            self.assertEqual(state.verify_linked(b'image', symbols, r, state.RENDERER)['linked_rva'], 0x5000)
            symbols['_slot']['address'] += 4
            with self.assertRaisesRegex(ValueError, 'label differs'):
                state.verify_linked(b'image', symbols, r, state.RENDERER)
            symbols['_slot']['address'] -= 4
            section.SizeOfRawData = 63
            with self.assertRaisesRegex(ValueError, 'file-backed'):
                state.verify_linked(b'image', symbols, r, state.RENDERER)

    def test_bundle_requires_all_disjoint_authenticated_regions(self):
        with tempfile.TemporaryDirectory() as tmp, patch('renderer_state.toolchain'):
            path = Path(tmp)/'bundle.json'
            path.write_text(json.dumps({'schema_version': 6}))
            with self.assertRaisesRegex(ValueError, 'Missing'):
                state.validate_bundle(path, 'code.json')
            path.write_text(json.dumps({'schema_version': state.BUNDLE_SCHEMA,
                                       **{key: {} for key, region in state.REGIONS if region != state.RENDERER}}))
            spans = [(128, 224), (64, 160)] + [(256+i*64, 320+i*64) for i in range(len(state.REGIONS)-2)]
            with patch('renderer_state.validate_region', side_effect=spans):
                with self.assertRaisesRegex(ValueError, 'overlap'):
                    state.validate_bundle(path, 'code.json')

    def perspective_recipe(self):
        r = recipe()
        r.update(anchor='_Ignition_LisaPerspectiveState', alignment=4,
                 region_rva=0xb630c, end_rva=0xb6440, region_bytes=308)
        r['aliases']['_slot']['rva'] = 0xb6318
        return r

    def test_perspective_preserves_bias_retained_values_and_every_zero_cell(self):
        r = self.perspective_recipe()
        expected = bytearray(308)
        struct.pack_into('<I', expected, 0x24, 12582912)
        struct.pack_into('<II', expected, 0x38, 15, 16)
        raw = state.render(r)
        self.assertEqual(Coff(raw).sections[0]['data'], expected)
        self.assertEqual(state.source_initializer(producer(bytes(expected), name=r['anchor']), r)
                         ['numeric_initializer_bytes'], 308)
        for offset in (0, 0x1c, 0x24, 0x28, 0x38, 0x3c, 307):
            altered = bytearray(expected)
            altered[offset] ^= 1
            with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'producer differs'):
                state.source_initializer(producer(bytes(altered), name=r['anchor']), r)

    def test_perspective_cannot_change_extent_or_omit_retained_words(self):
        r = self.perspective_recipe()
        for change in ({'end_rva': 0xb643c, 'region_bytes': 304},
                       {'alignment': 8}, {'region_rva': 0xb6314, 'end_rva': 0xb6444}):
            with self.subTest(change=change), self.assertRaises(ValueError):
                state.render(dict(r, **change))
        with self.assertRaises(ValueError):
            state.source_initializer(producer(bytes(308), name=r['anchor']), r)

    def test_perspective_link_requires_all_three_values_and_file_backing(self):
        r = self.perspective_recipe()
        payload = bytearray(state.numeric_payload(r))
        section = SimpleNamespace(Name=b'.data', Characteristics=0xc0000040,
                                  VirtualAddress=0x5000, Misc_VirtualSize=308, SizeOfRawData=308)
        pe = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000),
                             get_section_by_rva=lambda unused: section,
                             get_data=lambda start, size: bytes(payload))
        symbols = {n: dict(owner='lisa_perspective_state.obj', function=False, segment=3,
                           address=0x405000+offset) for n, offset in state.labels(r)}
        with patch('renderer_state.pefile.PE', return_value=pe):
            self.assertEqual(state.verify_linked(b'image', symbols, r, state.PERSPECTIVE)
                             ['initialized_bytes'], 308)
            payload[0x38] = 0
            with self.assertRaisesRegex(ValueError, 'initializer differs'):
                state.verify_linked(b'image', symbols, r, state.PERSPECTIVE)

    def test_bundle_rejects_each_missing_native_scratch_component(self):
        with tempfile.TemporaryDirectory() as tmp, patch('renderer_state.toolchain'):
            path = Path(tmp)/'bundle.json'
            base = {'schema_version': state.BUNDLE_SCHEMA,
                    **{key: {} for key, region in state.REGIONS if region != state.RENDERER}}
            for key, region in state.REGIONS:
                if region not in state.NATIVE_SPANS:
                    continue
                value = dict(base)
                value.pop(key)
                path.write_text(json.dumps(value))
                with self.subTest(component=key), self.assertRaisesRegex(ValueError, 'Missing'):
                    state.validate_bundle(path, 'code.json')

    def test_native_shaded_perspective_adjacency_rejects_even_one_extra_byte(self):
        recipes = [dict(anchor='_tail', region_rva=0xb3cde, end_rva=0xb3ce8, region_bytes=10),
                   dict(anchor='_shaded', region_rva=0xb3ce8, end_rva=0xb630c, region_bytes=9764),
                   dict(anchor='_perspective', region_rva=0xb630c, end_rva=0xb6440, region_bytes=308)]
        symbols = {'_tail': dict(function=False, owner='lisa_flat_tail_state.obj', segment=3, address=0x4ffff6),
                   '_shaded': dict(function=False, owner='lisa_shaded_state.obj', segment=3, address=0x500000),
                   '_perspective': dict(function=False, owner='lisa_perspective_state.obj', segment=3,
                                        address=0x500000+9764)}
        with patch('renderer_state.authenticate', side_effect=lambda root, region:
                   recipes[(state.FLAT_TAIL, state.SHADED, state.PERSPECTIVE).index(region)]):
            self.assertEqual(state.verify_native_layout(symbols)['verified_relative_bytes'], 10082)
            symbols['_perspective']['address'] += 1
            with self.assertRaisesRegex(ValueError, 'adjacency differs'):
                state.verify_native_layout(symbols)

    def test_native_halfword_tail_retains_its_ten_bytes_and_two_byte_alignment(self):
        r = self.perspective_recipe()
        r.update(anchor='_Ignition_LisaFlatTailState', region_rva=0xb3cde,
                 end_rva=0xb3ce8, region_bytes=10, alignment=2, element_bytes=2)
        r['aliases']['_slot']['rva'] = 0xb3ce4
        raw = state.render(r)
        self.assertEqual(Coff(raw).sections[0]['flags'], 0xc0200040)
        self.assertEqual(state.validate_object(raw, r)['initialized_bytes'], 10)
        with self.assertRaises(ValueError):
            state.render(dict(r, alignment=4))

    def test_halfword_span_preserves_all_134_bytes(self):
        r = dict(recipe(), region_bytes=134, end_rva=0x2086)
        with self.assertRaisesRegex(ValueError, 'span/alignment'):
            state.shape(r)
        r['element_bytes'] = 2
        rebuilt = state.validate_object(state.render(r), r)
        self.assertEqual(rebuilt['initialized_bytes'], 134)
        with self.assertRaisesRegex(ValueError, 'span/alignment'):
            state.shape(dict(r, region_bytes=133, end_rva=0x2085))

    def test_quad_state_preserves_four_byte_alignment(self):
        r = dict(recipe(), alignment=4, region_rva=0x201c, end_rva=0x20a8,
                 region_bytes=140)
        for entry in r['aliases'].values():
            entry['rva'] += 0x1c
        self.assertEqual(state.validate_object(state.render(r), r)['initialized_bytes'], 140)
        with self.assertRaisesRegex(ValueError, 'span/alignment'):
            state.shape(dict(r, alignment=8))

    def test_shaded_alignment_preserves_eight_byte_boundary(self):
        r = recipe()
        r.update(alignment=8, region_rva=0x2008, end_rva=0x2048)
        obj = state.render(r)
        self.assertEqual(Coff(obj).sections[0]['flags'], 0xc0400040)
        self.assertEqual(state.validate_object(obj, r)['initialized_bytes'], 64)
        for bad in (1, 16, True):
            with self.subTest(alignment=bad), self.assertRaises(ValueError):
                state.render(dict(r, alignment=bad))

    def test_numeric_data_and_relative_labels(self):
        r=recipe();c=Coff(state.render(r))
        self.assertEqual(c.sections[0]['data'],bytes(64))
        self.assertEqual([(s['name'],s['section'],s['value'])for s in c.symbols.values()],
                         [(r['anchor'],1,0),('_slot',1,8)])
        self.assertEqual(state.validate_object(state.render(r),r)['runtime_code_bytes'],0)
    def test_render_order_deterministic_and_overlapping_views_allowed(self):
        r=recipe();r['aliases']['_other']=copy.deepcopy(r['aliases']['_slot'])
        r['aliases']['_other']['declaration']['text']='extern unsigned int other;'
        s=copy.deepcopy(r);s['aliases']=dict(reversed(list(s['aliases'].items())))
        self.assertEqual(state.render(r),state.render(s))
    def test_view_extent_and_integer_types(self):
        for key,value in [('rva',0x1fff),('rva',0x2040),('rva',True),('bytes',57),('bytes',0),('bytes',True),('operand_rva',True),('operand_rva',-1)]:
            r=recipe();r['aliases']['_slot'][key]=value
            with self.subTest(key=key,value=value),self.assertRaises(ValueError):state.shape(r)
    def test_span_identity_and_alignment(self):
        for key,value in [('region_rva',0x2001),('region_bytes',63),('end_rva',0x2041),('target_sha256','A'*64)]:
            r=recipe();r[key]=value
            with self.subTest(key=key),self.assertRaises(ValueError):state.render(r)
    def test_extern_cannot_supply_initializer_or_foreign_name(self):
        for text in ['extern unsigned int slot=0;','extern unsigned int other;','extern unsigned int slot;\nint other;']:
            r=recipe();r['aliases']['_slot']['declaration']['text']=text
            with self.assertRaises(ValueError):state.render(r)
    def test_duplicate_anchor_rejected(self):
        r=recipe();r['anchor']='_slot'
        with self.assertRaises(ValueError):state.render(r)
    def test_absolute_function_or_code_rejected(self):
        r=recipe();raw=state.render(r);table=struct.unpack_from('<I',raw,8)[0]
        for offset,data in [(table+12,struct.pack('<h',-1)),(table+14,struct.pack('<H',32)),(56,struct.pack('<I',state.FLAGS|32))]:
            b=bytearray(raw);b[offset:offset+len(data)]=data
            with self.assertRaises(ValueError):state.validate_object(bytes(b),r)
    def test_changed_or_extra_payload_rejected(self):
        r=recipe();raw=state.render(r);b=bytearray(raw);b[60]=1
        for data in [bytes(b),raw+b'\0']:
            with self.assertRaises(ValueError):state.validate_object(data,r)
    def test_complete_source_numeric_initializer(self):
        self.assertEqual(state.source_initializer(producer(),recipe())['numeric_initializer_bytes'],64)
    def test_source_extent_code_mutability_and_nonzero_rejected(self):
        for data in [producer(bytes(63)),producer(bytes(63)+b'\1'),producer(flags=0xc0000060),
                     producer(flags=0x40000040),producer(kind=32),producer(name='_foreign')]:
            with self.subTest(hash=sha(data)),self.assertRaises(ValueError):state.source_initializer(data,recipe())
    def test_source_anchor_in_debug_section_rejected(self):
        raw=producer().replace(b'.ignrend',b'.debug$S')
        with self.assertRaises(ValueError):state.source_initializer(raw,recipe())
    def authenticate_fixture(self,change=None):
        with tempfile.TemporaryDirectory()as tmp:
            root=Path(tmp);(root/'decomp/metadata').mkdir(parents=True);(root/'decomp/src').mkdir()
            r=recipe()
            text='typedef char RendererState_slot[(sizeof(slot)==4) ? 1 : -1];'
            code=b'\xa1'+struct.pack('<I',0x402008)
            if change=='mid_instruction':r['aliases']['_slot']['operand_rva']+=1
            if change=='wrong_operand':code=b'\xa1'+struct.pack('<I',0x40200c)
            if change=='missing_size_guard':text=''
            (root/state.RECIPE).write_text(json.dumps(r));(root/state.SOURCE).write_text(text)
            (root/'decomp/src/owner.c').write_text('extern unsigned int slot;')
            (root/'proof.md').write_text('proof')
            (root/'decomp/matching.json').write_text(json.dumps(dict(global_symbols={'_slot':dict(va=0x402008,evidence='proof.md')})))
            image=SimpleNamespace(FILE_HEADER=SimpleNamespace(Machine=0x14c),OPTIONAL_HEADER=SimpleNamespace(Magic=0x10b),
              sections=[SimpleNamespace(Name=b'.data\0',Characteristics=0xc0000040,VirtualAddress=0x2000,SizeOfRawData=64,Misc_VirtualSize=64)],
              get_data=lambda a,n:bytes(n)if a==0x2000 else code)
            inv=[dict(source_path='decomp/src/renderer.c',code_ranges=[dict(rva=0x1000,byte_size=5)])]
            with patch('renderer_state.load_target',return_value=({'image_base':'0x400000'},b'target')),\
                 patch('renderer_state.pefile.PE',return_value=image),patch('renderer_state.inventory',return_value=inv):
                return state.authenticate(root)
    def test_original_instruction_and_compiled_size_guard_required(self):
        self.assertEqual(self.authenticate_fixture()['region_bytes'],64)
        for change in ['mid_instruction','wrong_operand','missing_size_guard']:
            with self.subTest(change=change),self.assertRaises(ValueError):self.authenticate_fixture(change)
    def test_consumer_validator_includes_root_anchor(self):
        r=recipe()
        with patch('renderer_state.check_consumers',return_value={'ok':True})as check:
            self.assertEqual(state.validate_consumers('manifest',r),{'ok':True})
            self.assertEqual(set(check.call_args.args[1]['aliases']),{'_slot',r['anchor']})


if __name__=='__main__':unittest.main()
