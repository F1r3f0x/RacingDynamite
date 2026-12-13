"""Order metadata must cover authenticated regions and every complete code owner."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import code_order as order
import raster_padding
from matching_core import sha
from windows_code_ranges import fingerprint, RAW_HASH, RANGE_HASH


def object_bytes(name):
    return (struct.pack('<HHIIIHH',0x14c,1,0,61,1,0,0)+b'.text\0\0\0'+
            struct.pack('<IIIIIIHHI',0,0,1,60,0,0,0,0,0x60501020)+b'\xc3'+
            name.encode().ljust(8,b'\0')+struct.pack('<IhHBB',0,1,0x20,2,0)+struct.pack('<I',4))


class CodeOrderTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.addCleanup(self.temp.cleanup)
        self.root=Path(self.temp.name)
        for folder in ['decomp/src','tools','docs','build/matching/fixture']:(self.root/folder).mkdir(parents=True,exist_ok=True)
        (self.root/order.TOOL).write_text('fixture policy')
        (self.root/'docs/evidence.md').write_text('authenticated fixture')
        (self.root/'decomp/toolchain.lock.json').write_text('{}')
        (self.root/'decomp/matching.json').write_text('{}')
        self.raw=b'\xc3'+bytes(15)+b'\xc3'
        self.sections=[dict(name='.text',rva=0x1000,virtual_size=17,raw_size=17,raw_offset=0,executable=True)]
        self.functions=[];regions=[];objects={}
        for name,rva in [('alpha',0x1000),('beta',0x1010)]:
            src='decomp/src/'+name+'.c';(self.root/src).write_text('void '+name+'(void) {}')
            region=dict(rva=rva,byte_size=1)
            self.functions.append(dict(rva=rva,byte_size=1,analysis_stage='reconstructed',source_path=src,
                                       symbol_name=name,code_ranges=[region],routine_hash_format=RAW_HASH,
                                       routine_sha256=fingerprint(self.raw,self.sections,rva,[region])))
            regions.append(dict(source=src,symbol='_'+name,**region))
            path=self.root/'build/matching/fixture'/(name+'.obj');path.write_bytes(object_bytes('_'+name))
            objects[src]=dict(exit_code=0,sha256=sha(path.read_bytes()),object=path.relative_to(self.root).as_posix())
        self.recipe=dict(schema_version=1,target_sha256=sha(self.raw),evidence='docs/evidence.md',regions=regions)
        self.manifest=dict(inputs={'fixture':'current'},toolchain_lock=sha(b'{}'),objects=objects)
        self.path=self.root/'build/matching/fixture/build.json'
        self.patches=[patch('code_order.load_target',return_value=({},self.raw)),
                      patch('code_order.pe_inventory',return_value=(None,self.sections)),
                      patch('code_order.inventory',side_effect=lambda root:self.functions),
                      patch('code_order.input_hashes',return_value={'fixture':'current'})]
        for p in self.patches:p.start();self.addCleanup(p.stop)
        self.write()

    def write(self):
        (self.root/order.RECIPE).write_text(json.dumps(self.recipe))
        self.path.write_text(json.dumps(self.manifest))

    def test_authenticate_and_complete_compiled_coverage(self):
        self.assertEqual(order.authenticate(self.root),self.recipe)
        result=order.validate(self.root,self.path)
        self.assertEqual((result['functions'],result['complete_source_owners'],result['complete_compiled_bytes']),(2,2,2))
        self.assertFalse(result['original_absolute_placement_recovered'])

    def test_runtime_owner_requires_archive_provenance_as_well_as_code_coverage(self):
        source = 'docs/library/alpha.json'
        self.functions[0]['source_path'] = source
        self.recipe['regions'][0]['source'] = source
        self.manifest['objects'][source] = self.manifest['objects'].pop('decomp/src/alpha.c')
        self.write()
        with self.assertRaisesRegex(ValueError, 'Invalid complete code-order source'):
            order.validate(self.root, self.path)

    def test_correct_body_in_wrong_compiler_section_fails(self):
        obj = self.manifest['objects']['decomp/src/alpha.c']
        path = self.root/obj['object']
        data = path.read_bytes().replace(b'.text\0\0\0', b'code\0\0\0\0')
        path.write_bytes(data)
        obj['sha256'] = sha(data)
        self.write()
        with self.assertRaisesRegex(ValueError, 'wrong section'):
            order.validate(self.root, self.path)

    def test_c_linker_dialect_retains_distinct_exit_and_stdcall_names(self):
        self.assertEqual([order.linker_name(n)for n in ['_exit','__exit','___raise_exc','_Callback@16']],
                         ['exit','_exit','__raise_exc','Callback@16'])
        self.assertEqual(order.text(self.recipe),b'alpha\nbeta\n')
        for n in ['alpha','?cpp@@','_alpha\nbeta','_a@x','_a b']:
            with self.subTest(n=n),self.assertRaises(ValueError):order.linker_name(n)

    def test_missing_or_partial_policy_fails(self):
        (self.root/order.TOOL).unlink()
        with self.assertRaisesRegex(ValueError,'checker'):order.authenticate(self.root)

    def test_target_and_original_fingerprints_are_checked(self):
        self.recipe['target_sha256']='0'*64;self.write()
        with self.assertRaisesRegex(ValueError,'target differs'):order.authenticate(self.root)
        self.recipe['target_sha256']=sha(self.raw);self.write();self.functions[0]['routine_sha256']='0'*64
        with self.assertRaisesRegex(ValueError,'fingerprint'):order.authenticate(self.root)

    def test_omitted_or_changed_original_region_fails(self):
        original=deepcopy(self.recipe)
        for change in ['omit','rva','size','source']:
            self.recipe=deepcopy(original)
            if change=='omit':self.recipe['regions'].pop()
            elif change=='rva':self.recipe['regions'][1]['rva']+=1
            elif change=='size':self.recipe['regions'][1]['byte_size']+=1
            else:self.recipe['regions'][1]['source']='decomp/src/foreign.c'
            self.write()
            with self.subTest(change=change),self.assertRaisesRegex(ValueError,'every current'):order.authenticate(self.root)

    def test_duplicate_unordered_overlapping_or_foreign_regions_fail(self):
        for change in ['duplicate','reverse','overlap','traversal','symbol']:
            r=deepcopy(self.recipe)
            if change=='duplicate':r['regions'].append(deepcopy(r['regions'][0]))
            elif change=='reverse':r['regions'].reverse()
            elif change=='overlap':r['regions'][1]['rva']=r['regions'][0]['rva']
            elif change=='traversal':r['regions'][0]['source']='decomp/src/../foreign.c'
            else:r['regions'][1]['symbol']=r['regions'][0]['symbol']
            with self.subTest(change=change),self.assertRaises(ValueError):order.shape(r)

    def test_explicit_multirange_mapping_is_not_flattened_or_guessed(self):
        f=self.functions[0];f['code_ranges'].append(self.functions[1]['code_ranges'][0]);f['byte_size']=2
        f['routine_hash_format']=RANGE_HASH;f['routine_sha256']=fingerprint(self.raw,self.sections,f['rva'],f['code_ranges'],explicit=True)
        self.functions=[f]
        cfg=dict(object_regions={hex(f['rva']):['_alpha','_tail']})
        regions=order.collect(self.functions,cfg,self.raw,self.sections)
        self.assertEqual([(r['symbol'],r['rva'],r['byte_size'])for r in regions],[('_alpha',0x1000,1),('_tail',0x1010,1)])
        with self.assertRaisesRegex(ValueError,'all complete'):order.collect(self.functions,{},self.raw,self.sections)

    def test_partial_compiler_source_set_fails(self):
        self.manifest['objects'].pop('decomp/src/beta.c');self.write()
        with self.assertRaisesRegex(ValueError,'every complete source'):order.validate(self.root,self.path)

    def test_unmapped_complete_compiled_function_fails(self):
        item=self.manifest['objects']['decomp/src/beta.c'];path=self.root/item['object'];path.write_bytes(object_bytes('_other'));item['sha256']=sha(path.read_bytes());self.write()
        with self.assertRaisesRegex(ValueError,'every complete compiled'):order.validate(self.root,self.path)

    def test_altered_failed_stale_or_duplicate_compiler_artifacts_fail(self):
        saved=deepcopy(self.manifest)
        for change in ['hash','failed','stale','lock','duplicate']:
            self.manifest=deepcopy(saved)
            item=self.manifest['objects']['decomp/src/alpha.c']
            if change=='hash':item['sha256']='0'*64
            elif change=='failed':item['exit_code']=1
            elif change=='stale':self.manifest['inputs']={}
            elif change=='lock':self.manifest['toolchain_lock']='0'*64
            else:self.manifest['objects']['decomp/src/beta.c']=deepcopy(item)
            self.write()
            with self.subTest(change=change),self.assertRaises(ValueError):order.validate(self.root,self.path)

    def test_emit_binds_exact_text_and_current_manifest(self):
        d=self.root/'build/order';d.mkdir()
        path,result=order.emit(self.root,self.path,d)
        self.assertEqual(path.read_bytes(),b'alpha\nbeta\n')
        self.assertEqual(result['order_sha256'],sha(path.read_bytes()))
        self.assertEqual(result['source_manifest_sha256'],sha(self.path.read_bytes()))

    def test_map_verifies_order_and_owner_without_assigning_addresses(self):
        text=' 0001:00000000 _alpha 00409000 f alpha.obj\n 0001:00000010 _beta 00409010 f beta.obj\n'
        self.assertEqual(order.validate_map(self.recipe,text)['correctly_ordered_functions'],2)
        with self.assertRaisesRegex(ValueError,'ignored'):
            order.validate_map(self.recipe,text,'LINK : warning LNK4037: ignored source')
        for bad in [text.replace('00409000','00409020'),text.replace('00409010','00409000'),
                    text.replace('beta.obj','foreign.obj'),text.splitlines()[0]+'\n',text.replace(' f beta.obj',' beta.obj')]:
            with self.subTest(text=bad),self.assertRaises(ValueError):order.validate_map(self.recipe,bad)


class LinkedSectionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = order.load_target()
        cls.recipe = dict(regions=[dict(symbol='edge', rva=0x24ec80, byte_size=286)])
        cls.fn = dict(symbol='edge', linked_va=0x64ec80, complete_bytes=286)

    def test_membership_requires_the_whole_linked_extent(self):
        result = order.validate_linked_sections(self.recipe, self.original, self.original, [self.fn])
        self.assertEqual(result['section_functions'], {'code': 1})
        for items in ([], [self.fn, self.fn], [dict(self.fn, linked_va=0x401000)],
                      [dict(self.fn, linked_va=0x64f596)]):
            with self.subTest(items=items), self.assertRaises(ValueError):
                order.validate_linked_sections(self.recipe, self.original, self.original, items)

    def test_raster_marker_contains_no_payload_or_public_symbol(self):
        from matching_core import Coff
        data = raster_padding.render([])
        coff = Coff(data)
        self.assertEqual(data[20:28], b'code\0\0\0\0')
        self.assertEqual(len(coff.sections), 1)
        self.assertEqual(coff.sections[0], dict(size=0, data=b'', flags=0xc0100040, relocations=[]))
        self.assertEqual(coff.symbols, {})
        self.assertEqual(len(data), 64)

    def test_section_permissions_are_compared_independently(self):
        import pefile
        pe = pefile.PE(data=self.original)
        sec = pe.get_section_by_rva(0x24ec80)
        changed = bytearray(self.original)
        struct.pack_into('<I', changed, sec.get_field_absolute_offset('Characteristics'),
                         sec.Characteristics | 0x20000000)
        with self.assertRaisesRegex(ValueError, 'characteristics'):
            order.validate_linked_sections(self.recipe, self.original, bytes(changed), [self.fn])

    def test_raster_layout_requires_relative_entry_and_complete_extent(self):
        result = order.validate_linked_sections(
            self.recipe, self.original, self.original, [self.fn], require_raster_placement=True)
        self.assertEqual(result['raster_section_relative_placements_verified'], 1)
        for fn in (dict(self.fn, linked_va=self.fn['linked_va'] + 1),
                   dict(self.fn, complete_bytes=self.fn['complete_bytes'] - 1)):
            with self.assertRaisesRegex(ValueError, 'relative placement or extent'):
                order.validate_linked_sections(
                    self.recipe, self.original, self.original, [fn], require_raster_placement=True)

    def test_raster_alignment_only_changes_header_bits(self):
        section = dict(rva=0x2000, virtual_size=18, raw_size=32)
        recipe = dict(regions=[
            dict(source='before.c', symbol='_before', rva=0x2000, byte_size=3),
            dict(source='edge.c', symbol='_edge', rva=0x2010, byte_size=1),
            dict(source='tail.c', symbol='_tail', rva=0x2011, byte_size=1),
        ])
        owners = order.raster_alignment(recipe, section)
        edge = object_bytes('_edge').replace(b'.text\0\0\0', b'.raster\0')
        one_byte = bytearray(edge)
        struct.pack_into('<I', one_byte, 56, 0x60101020)
        aligned, changes = order.align_raster_object(edge, owners['edge.c'])
        self.assertEqual(aligned, bytes(one_byte))
        self.assertEqual(changes['_edge']['linker_alignment'], 1)
        tail = edge.replace(b'_edge\0\0\0', b'_tail\0\0\0')
        dense, changes = order.align_raster_object(tail, owners['tail.c'])
        self.assertEqual(dense, bytes(one_byte).replace(b'_edge\0\0\0', b'_tail\0\0\0'))
        self.assertEqual(changes['_tail']['linker_alignment'], 1)
        with self.assertRaisesRegex(ValueError, 'extent, section or alignment'):
            order.align_raster_object(object_bytes('_edge'), owners['edge.c'])
        recipe['regions'][1]['rva'] -= 1
        with self.assertRaisesRegex(ValueError, 'Unsupported original raster alignment'):
            order.raster_alignment(recipe, section)

    def test_raster_padding_authenticates_every_gap_and_packages_its_bytes(self):
        from matching_core import Coff
        recipe = order.authenticate()
        producer = (bytes.fromhex('87 db'), bytes.fromhex('90'), bytes(3))
        payloads = raster_padding.authenticate(self.original, recipe, producer)
        self.assertEqual((len(payloads), sum(len(data) for _, data in payloads)), (21, 150))
        expected = {row['symbol']: data for row, data in payloads}
        coff = Coff(raster_padding.render(payloads))
        exports = {s['name']: coff.sections[s['section'] - 1] for s in coff.symbols.values()
                   if s['storage'] == 2}
        self.assertEqual({name: entry['data'] for name, entry in exports.items()}, expected)
        self.assertTrue(all(not entry['relocations'] for entry in exports.values()))
        with self.assertRaisesRegex(ValueError, 'Raster padding bytes or relocations differ'):
            raster_padding.authenticate(self.original, recipe, (producer[0], b'\xcc', producer[2]))


if __name__=='__main__':unittest.main()
