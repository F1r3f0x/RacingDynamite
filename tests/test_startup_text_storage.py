"""Adversarial checks for the complete shared startup/font text contribution."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import startup_text_storage as text
from matching_core import sha
from workflow import check_startup_text_storage


def fixture():
    result = {}
    for name, (source, _, _, _) in text.ROOTS.items():
        refs, code = [], bytearray()
        for (owner, addend), count in text.FIELDS.items():
            if owner != name:
                continue
            for _ in range(count):
                refs.append((len(code) + 1, text.SPAN, 6))
                code += b'\x68' + struct.pack('<I', addend)
        code += b'\xc3'
        sections = []
        symbols = {}
        if source == text.SOURCE:
            sections.append(dict(data=text.render(), size=text.SIZE, flags=0xc0400040, relocations=[]))
            symbols[0] = dict(name=text.SPAN, value=0, section=1, storage=2, type=0)
        sections.append(dict(data=bytes(code), size=len(code), flags=0x60501020, relocations=refs))
        symbols[1] = dict(name=name, value=0, section=len(sections), storage=2, type=0x20)
        def function(requested, expected=name, section=sections[-1]):
            if requested != expected:
                raise ValueError('Wrong fixture function')
            return section['data'], section['relocations']
        result[source] = SimpleNamespace(symbols=symbols, sections=sections, function=function)
    return result


class StartupTextStorageTests(unittest.TestCase):
    def test_every_initializer_byte_including_zero_cells_is_checked(self):
        for offset in range(text.SIZE):
            coff = fixture()[text.SOURCE]
            changed = bytearray(coff.sections[0]['data']); changed[offset] ^= 1
            coff.sections[0]['data'] = bytes(changed)
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                text.compiled_record(coff)

    def test_permissions_extent_relocations_and_backing_fail_closed(self):
        for fault in ('absent', 'duplicate', 'private', 'common', 'readonly', 'code',
                      'comdat', 'bss', 'truncated', 'extra', 'offset', 'pointer'):
            coff = fixture()[text.SOURCE]
            if fault == 'absent': del coff.symbols[0]
            elif fault == 'duplicate': coff.symbols[2] = dict(coff.symbols[0])
            elif fault == 'private': coff.symbols[0]['storage'] = 3
            elif fault == 'common': coff.symbols[0].update(section=0, value=text.SIZE)
            elif fault == 'readonly': coff.sections[0]['flags'] &= ~0x80000000
            elif fault == 'code': coff.sections[0]['flags'] |= 0x20000020
            elif fault == 'comdat': coff.sections[0]['flags'] |= 0x1000
            elif fault == 'bss': coff.sections[0]['flags'] |= 0x80
            elif fault == 'truncated': coff.sections[0]['data'] = coff.sections[0]['data'][:-1]
            elif fault == 'extra': coff.sections[0]['size'] += 1
            elif fault == 'offset': coff.symbols[0]['value'] = 4
            else: coff.sections[0]['relocations'] = [(0, '_pointer', 6)]
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                text.compiled_record(coff)

    def test_retired_aliases_and_forged_section_metadata_are_rejected(self):
        for name in (*text.LEGACY, '_foreign', '.forged'):
            coff = fixture()[text.SOURCE]
            coff.symbols[2] = dict(coff.symbols[0], name=name, value=64)
            with self.subTest(name=name), self.assertRaises(ValueError): text.compiled_record(coff)
        coff = fixture()[text.SOURCE]
        coff.symbols[2] = dict(name='.data', value=0, section=1, storage=3, type=0,
                               aux=struct.pack('<IH', text.SIZE, 0) + bytes(12))
        text.compiled_record(coff)
        coff.symbols[2]['aux'] = struct.pack('<IH', text.SIZE - 1, 0) + bytes(12)
        with self.assertRaises(ValueError): text.compiled_record(coff)

    def test_all_field_operands_and_foreign_consumers_are_checked(self):
        self.assertEqual(len(text.compiled_consumers(fixture())), 18)
        for source in (text.SOURCE, text.PLATFORM):
            for fault in ('kind', 'offset', 'missing', 'opcode', 'foreign', 'legacy'):
                coffs = fixture(); coff = coffs[source]; sec = coff.sections[-1]
                offset, name, kind = sec['relocations'][0]
                if fault == 'kind': sec['relocations'][0] = (offset, name, 20)
                elif fault == 'offset':
                    data = bytearray(sec['data']); data[offset] ^= 1; sec['data'] = bytes(data)
                elif fault == 'missing': sec['relocations'].pop()
                elif fault == 'opcode': sec['data'] = b'\xb8' + sec['data'][1:]
                elif fault == 'foreign': coffs['foreign.c'] = deepcopy(coff)
                else: sec['relocations'][0] = (offset, text.LEGACY[0], kind)
                with self.subTest(source=source, fault=fault), self.assertRaises(ValueError):
                    text.compiled_consumers(coffs)

    def test_foreign_backing_and_noncode_references_are_rejected(self):
        coffs = fixture(); coffs['foreign.c'] = deepcopy(coffs[text.SOURCE])
        with self.assertRaisesRegex(ValueError, 'Foreign'): text.compiled_consumers(coffs)
        coffs = fixture(); coffs[text.SOURCE].sections[0]['relocations'] = [(0, text.SPAN, 6)]
        with self.assertRaises(ValueError): text.compiled_consumers(coffs)

    def test_codeview_declaration_is_qualified_separately_from_runtime_consumers(self):
        name = b'g_gameStartupText'
        data = (struct.pack('<IHHIHHB', 1, 11 + len(name), 0x202, 0, 0, 0x1000,
                            len(name)) + name)
        for fault in (None, 'flags', 'signature', 'length', 'kind', 'name', 'offset',
                      'segment', 'relocation', 'missing', 'extra', 'metadata', 'foreign'):
            coffs = fixture(); coff = coffs[text.PLATFORM]
            section = dict(data=data, size=len(data), flags=0x42100048,
                           relocations=[(8, text.SPAN, 11), (12, text.SPAN, 10)])
            coff.sections.append(section)
            coff.symbols[10] = dict(name='.debug$S', storage=3, type=0, value=0,
                                    section=len(coff.sections))
            if fault == 'flags': section['flags'] |= 0x20
            elif fault == 'metadata': coff.symbols[10]['name'] = '.data'
            elif fault == 'relocation': section['relocations'][0] = (8, text.SPAN, 6)
            elif fault == 'missing': section['relocations'].pop()
            elif fault == 'extra': section['relocations'].append((0, text.SPAN, 6))
            elif fault == 'foreign': coffs['foreign.c'] = coffs.pop(text.PLATFORM)
            elif fault:
                offset = dict(signature=0, length=4, kind=6, name=17, offset=8, segment=12)[fault]
                changed = bytearray(data); changed[offset] ^= 1; section['data'] = bytes(changed)
            if fault is None:
                self.assertEqual(len(text.compiled_consumers(coffs)), 18)
            else:
                with self.subTest(fault=fault), self.assertRaises(ValueError):
                    text.compiled_consumers(coffs)

    def test_linked_ownership_bytes_and_every_actual_pointer_are_checked(self):
        coffs = fixture()
        symbols = {text.SPAN: dict(address=0x4a0000, owner='resources.obj', function=False),
                   '_Game_InitResources': dict(address=0x412000, owner='platform.obj', function=True),
                   '_Game_InitFonts': dict(address=0x418000, owner='resources.obj', function=True)}
        values = {symbols[r['owner']]['address'] - 0x400000 + r['offset']:
                  struct.pack('<I', symbols[text.SPAN]['address'] + r['addend'])
                  for r in text.compiled_consumers(coffs)}
        image = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000),
                                get_data=lambda rva, size: values[rva])
        with patch.object(text, 'authenticate'), patch.object(text.pefile, 'PE', return_value=image), \
                patch.object(text, 'writable', return_value=text.render()) as read:
            proof = text.verify_linked(b'o', b'l', coffs, symbols)
            self.assertEqual(proof['actual_field_operands'], 18)
            self.assertFalse(proof['function_match_certified'])
            for rva, value in values.items():
                values[rva] = bytes(4)
                with self.subTest(rva=rva), self.assertRaisesRegex(ValueError, 'field pointer'):
                    text.verify_linked(b'o', b'l', coffs, symbols)
                values[rva] = value
            for name in symbols:
                changed = deepcopy(symbols); changed[name]['owner'] = 'foreign.obj'
                with self.assertRaisesRegex(ValueError, 'ownership'): text.verify_linked(b'o', b'l', coffs, changed)
            read.return_value = bytes(text.SIZE)
            with self.assertRaisesRegex(ValueError, 'span differs'): text.verify_linked(b'o', b'l', coffs, symbols)

    def test_partial_stale_or_tampered_manifests_are_rejected(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder); (root / 'decomp').mkdir(); (root / 'docs').mkdir()
            (root / 'docs/evidence.md').write_text('evidence')
            (root / 'decomp/matching.json').write_text(json.dumps(dict(global_symbols={text.SPAN: dict(va=text.BASE, evidence='docs/evidence.md')})))
            (root / 'decomp/toolchain.lock.json').write_text('lock')
            path = root / 'build/matching/current/build.json'; path.parent.mkdir(parents=True)
            rows, objects = [], {}
            coffs = fixture()
            for name, (source, rva, size, _) in text.ROOTS.items():
                rows.append(dict(rva=rva, source_path=source, analysis_stage='reconstructed', code_ranges=[dict(rva=rva, byte_size=size)]))
                obj = path.parent / Path(source).with_suffix('.obj').name; obj.write_text(source)
                objects[source] = dict(object=obj.relative_to(root).as_posix(), exit_code=0, sha256=sha(obj.read_bytes()))
            manifest = dict(objects=objects, inputs={}, toolchain_lock=sha(b'lock'))
            with patch.object(text, 'load_target', return_value=({}, b'o')), patch.object(text, 'authenticate'), \
                    patch.object(text, 'inventory', return_value=rows) as inv, patch.object(text, 'input_hashes', return_value={}), \
                    patch.object(text, 'Coff', side_effect=lambda data: coffs[data.decode()]):
                path.write_text(json.dumps(manifest)); self.assertTrue(text.validate(root, path)['compiled'])
                for fault in ('owner', 'extent', 'inputs', 'lock', 'object', 'compile'):
                    changed = deepcopy(manifest); inv.return_value = deepcopy(rows)
                    if fault == 'owner': changed['objects'].pop(text.PLATFORM)
                    elif fault == 'extent': inv.return_value[0]['code_ranges'][0]['byte_size'] -= 1
                    elif fault == 'inputs': changed['inputs'] = {'changed': 'hash'}
                    elif fault == 'lock': changed['toolchain_lock'] = 'changed'
                    elif fault == 'object': changed['objects'][text.SOURCE]['sha256'] = 'changed'
                    else: changed['objects'][text.PLATFORM]['exit_code'] = 2
                    path.write_text(json.dumps(changed))
                    with self.subTest(fault=fault), self.assertRaises(ValueError): text.validate(root, path)

    def test_gate_rejects_missing_recipe_or_changed_manifest(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder); (root / 'decomp').mkdir()
            (root / 'decomp/matching.json').write_text(json.dumps(dict(global_symbols={text.SPAN: {}})))
            with self.assertRaisesRegex(ValueError, 'recipe is missing'): check_startup_text_storage(root, {'artifacts': {}})
            helper = root / 'tools/startup_text_storage.py'; helper.parent.mkdir(); helper.write_text('adopted')
            with self.assertRaisesRegex(ValueError, 'one complete build manifest'): check_startup_text_storage(root, {'artifacts': {}})
            path = root / 'build/matching/current/build.json'; path.parent.mkdir(parents=True); path.write_text('{}')
            report = dict(artifacts={path.relative_to(root).as_posix(): sha(path.read_bytes())})
            with patch.object(text, 'validate', return_value={}): check_startup_text_storage(root, report)
            path.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError, 'differs from comparison'): check_startup_text_storage(root, report)

    def test_authentic_data_does_not_certify_function_or_image_equality(self):
        result = text.validate()
        self.assertEqual(result['initialized_bytes'], 444)
        self.assertEqual(result['native_references'], 18)
        self.assertFalse(result['compiled'])
        self.assertFalse(result['function_match_certified'])
        self.assertFalse(result['exact_executable_equality'])
