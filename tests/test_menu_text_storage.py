"""Adversarial checks for writable menu text and its actual field pointers."""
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
import menu_text_storage as text
from matching_core import sha
from workflow import check_menu_text_storage


def fixture():
    data = bytes(8) + text.render() + bytes(8)
    sections = [dict(data=data, size=len(data), flags=0xc0400040, relocations=[]),
                dict(data=b'\x68' + bytes(4) + b'\x68' + bytes(4) + b'\xc3', size=11, flags=0x60501020,
                     relocations=[(1, text.SPAN, 6), (6, text.SPAN, 6)]),
                dict(data=b'\xb8' + struct.pack('<I', 24) + b'\xc3', size=6, flags=0x60501020,
                     relocations=[(1, text.SPAN, 6)])]
    symbols = {0: dict(name=text.SPAN, value=8, section=1, storage=2, type=0),
               1: dict(name=text.FRAME, value=0, section=2, storage=2, type=0x20),
               2: dict(name=text.BACKGROUND, value=0, section=3, storage=2, type=0x20)}
    return SimpleNamespace(symbols=symbols, sections=sections,
                           function=lambda name: (sections[1 if name == text.FRAME else 2]['data'],
                                                  sections[1 if name == text.FRAME else 2]['relocations']))


class MenuTextStorageTests(unittest.TestCase):
    def test_semantic_text_opaque_zeros_and_three_field_pointers(self):
        self.assertEqual(text.render(), b'SELECT YOUR LANGUAGE\0\0\0\0WWW|\0\0\0\0')
        coff = fixture(); symbol, _ = text.compiled_record(coff)
        self.assertEqual(symbol['value'], 8)
        self.assertEqual(len(text.compiled_consumers(coff)), 3)

    def test_all_32_initializer_bytes_are_checked(self):
        for offset in range(8, 40):
            coff = fixture(); data = bytearray(coff.sections[0]['data']); data[offset] ^= 1
            coff.sections[0]['data'] = bytes(data)
            with self.subTest(offset=offset), self.assertRaises(ValueError): text.compiled_record(coff)

    def test_storage_permissions_extent_and_ownership_fail_closed(self):
        for fault in ['absent', 'duplicate', 'private', 'common', 'readonly', 'code', 'comdat', 'bss', 'truncated', 'negative', 'crossing_pointer']:
            coff = fixture()
            if fault == 'absent': del coff.symbols[0]
            elif fault == 'duplicate': coff.symbols[3] = dict(coff.symbols[0])
            elif fault == 'private': coff.symbols[0]['storage'] = 3
            elif fault == 'common': coff.symbols[0]['section'] = 0
            elif fault == 'readonly': coff.sections[0]['flags'] &= ~0x80000000
            elif fault == 'code': coff.sections[0]['flags'] |= 0x20000020
            elif fault == 'comdat': coff.sections[0]['flags'] |= 0x1000
            elif fault == 'bss': coff.sections[0]['flags'] |= 0x80
            elif fault == 'negative': coff.symbols[0]['value'] = -1
            elif fault == 'crossing_pointer': coff.sections[0]['relocations'] = [(5, '_pointer', 6)]
            else: coff.sections[0]['data'] = coff.sections[0]['data'][:-1]
            with self.subTest(fault=fault), self.assertRaises(ValueError): text.compiled_record(coff)

    def test_legacy_foreign_and_fake_section_records_are_rejected(self):
        for name in [*text.LEGACY, '_foreign', '.forged']:
            coff = fixture(); coff.symbols[3] = dict(coff.symbols[0], name=name, value=16)
            with self.subTest(name=name), self.assertRaises(ValueError): text.compiled_record(coff)
        coff = fixture(); coff.sections[1]['relocations'][0] = (1, text.LEGACY[0], 6)
        with self.assertRaisesRegex(ValueError, 'Legacy'): text.no_legacy(coff)
        coff = fixture(); coff.symbols[0]['value'] = 0
        coff.sections[0].update(data=text.render() + bytes(8), size=40)
        coff.symbols[3] = dict(name='.data', section=1, value=0, storage=3, type=0,
                               aux=struct.pack('<IH', 40, 0) + bytes(12))
        text.compiled_record(coff)
        coff.symbols[3]['aux'] = struct.pack('<IH', 32, 0) + bytes(12)
        with self.assertRaises(ValueError): text.compiled_record(coff)

    def test_field_offsets_kinds_pointer_forms_and_consumers_are_checked(self):
        for fault in ['offset', 'kind', 'missing', 'extra', 'arithmetic', 'indexed', 'foreign']:
            coff = fixture()
            if fault == 'offset': coff.sections[2]['data'] = b'\xb8' + struct.pack('<I', 21) + b'\xc3'
            elif fault == 'kind': coff.sections[2]['relocations'] = [(1, text.SPAN, 20)]
            elif fault == 'missing': coff.sections[1]['relocations'].pop()
            elif fault == 'extra': coff.sections[1]['relocations'].append((1, text.SPAN, 6))
            elif fault == 'arithmetic': coff.sections[2]['data'] = b'\x05' + struct.pack('<I', 24) + b'\xc3'
            elif fault == 'indexed':
                coff.sections[2]['data'] = b'\x8d\x80' + struct.pack('<I', 24) + b'\xc3'
                coff.sections[2]['relocations'] = [(2, text.SPAN, 6)]
            else:
                coff.sections.append(dict(coff.sections[2]))
                coff.symbols[3] = dict(coff.symbols[2], name='_foreign', section=4)
            with self.subTest(fault=fault), self.assertRaises(ValueError): text.compiled_consumers(coff)

    def test_file_backing_permissions_and_fixups_are_checked(self):
        section = SimpleNamespace(Characteristics=0xc0000040, VirtualAddress=0x80000,
                                  SizeOfRawData=64, Misc_VirtualSize=64)
        image = SimpleNamespace(get_section_by_rva=lambda rva: section,
                                get_data=lambda rva, size: text.render(), parse_data_directories=lambda **kw: None,
                                DIRECTORY_ENTRY_BASERELOC=[])
        self.assertEqual(text.writable(image, 0x80008), text.render())
        for fault in ['readonly', 'code', 'unbacked', 'pointer']:
            old = deepcopy(section)
            if fault == 'readonly': section.Characteristics = 0x40000040
            elif fault == 'code': section.Characteristics |= 0x20000020
            elif fault == 'unbacked': section.SizeOfRawData = 39
            else: image.DIRECTORY_ENTRY_BASERELOC = [SimpleNamespace(entries=[SimpleNamespace(type=3, rva=0x80005)])]
            with self.subTest(fault=fault), self.assertRaises(ValueError): text.writable(image, 0x80008)
            section.__dict__.update(old.__dict__); image.DIRECTORY_ENTRY_BASERELOC = []

    def test_linked_span_ownership_and_each_actual_operand_are_checked(self):
        coff = fixture(); addresses = {text.SPAN: 0x480008, text.FRAME: 0x410000, text.BACKGROUND: 0x410100}
        symbols = {name: dict(address=va, owner='menu.obj', function=name != text.SPAN) for name, va in addresses.items()}
        actual = {}
        for name in text.ROOTS:
            code, refs = coff.function(name); data = bytearray(code)
            for offset, _, _ in refs: struct.pack_into('<I', data, offset, addresses[text.SPAN] + struct.unpack_from('<I', code, offset)[0])
            actual[addresses[name] - 0x400000] = data
        def get_data(rva, size):
            for start, code in actual.items():
                if start <= rva < start + len(code): return bytes(code[rva - start:rva - start + size])
            return b''
        image = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000), get_data=get_data)
        with patch.object(text, 'authenticate'), patch.object(text.pefile, 'PE', return_value=image), \
                patch.object(text, 'writable', return_value=text.render()) as read:
            proof = text.verify_linked(b'o', b'l', coff, symbols)
            self.assertEqual(proof['actual_field_operands'], 3)
            self.assertFalse(proof['function_match_certified'])
            for ref in text.compiled_consumers(coff):
                code = actual[addresses[ref['owner']] - 0x400000]; code[ref['offset']] ^= 1
                with self.assertRaisesRegex(ValueError, 'field pointer'): text.verify_linked(b'o', b'l', coff, symbols)
                code[ref['offset']] ^= 1
            for name in symbols:
                bad = deepcopy(symbols); bad[name]['owner'] = 'foreign.obj'
                with self.assertRaisesRegex(ValueError, 'ownership'): text.verify_linked(b'o', b'l', coff, bad)
            read.return_value = bytes(32)
            with self.assertRaisesRegex(ValueError, 'span differs'): text.verify_linked(b'o', b'l', coff, symbols)

    def test_manifest_rejects_missing_owners_stale_inputs_and_changed_objects(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder); (root / 'decomp').mkdir(); (root / 'docs').mkdir()
            (root / 'docs/evidence.md').write_text('evidence')
            (root / 'decomp/matching.json').write_text(json.dumps(dict(global_symbols={text.SPAN: dict(va=text.BASE, evidence='docs/evidence.md')})))
            (root / 'decomp/toolchain.lock.json').write_text('lock')
            path = root / 'build/matching/current/build.json'; path.parent.mkdir(parents=True)
            obj = path.parent / 'menu.obj'; obj.write_bytes(b'fixture')
            rows = [dict(rva=rva, source_path=text.SOURCE, analysis_stage='reconstructed', code_ranges=[dict(rva=rva, byte_size=size)]) for rva, size, _ in text.ROOTS.values()]
            manifest = dict(objects={text.SOURCE: dict(object=obj.relative_to(root).as_posix(), exit_code=0, sha256=sha(obj.read_bytes()))}, inputs={}, toolchain_lock=sha(b'lock'))
            with patch.object(text, 'load_target', return_value=({}, b'original')), patch.object(text, 'authenticate'), \
                    patch.object(text, 'inventory', return_value=rows) as inv, patch.object(text, 'input_hashes', return_value={}), \
                    patch.object(text, 'Coff', return_value=fixture()):
                path.write_text(json.dumps(manifest)); self.assertTrue(text.validate(root, path)['compiled'])
                for fault in ['owner', 'extent', 'inputs', 'lock', 'object', 'compile']:
                    changed = deepcopy(manifest); inv.return_value = deepcopy(rows)
                    if fault == 'owner': inv.return_value.append(dict(rva=1, source_path='foreign.c', analysis_stage='reconstructed'))
                    elif fault == 'extent': inv.return_value[0]['code_ranges'][0]['byte_size'] -= 1
                    elif fault == 'inputs': changed['inputs'] = {'changed': 'hash'}
                    elif fault == 'lock': changed['toolchain_lock'] = 'changed'
                    elif fault == 'object': changed['objects'][text.SOURCE]['sha256'] = 'changed'
                    else: changed['objects'][text.SOURCE]['exit_code'] = 2
                    path.write_text(json.dumps(changed))
                    with self.subTest(fault=fault), self.assertRaises(ValueError): text.validate(root, path)

    def test_gate_cannot_lose_recipe_or_accept_changed_manifest(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder); config = root / 'decomp/matching.json'; config.parent.mkdir()
            config.write_text(json.dumps(dict(global_symbols={text.SPAN: {}})))
            with self.assertRaisesRegex(ValueError, 'recipe is missing'): check_menu_text_storage(root, {'artifacts': {}})
            helper = root / 'tools/menu_text_storage.py'; helper.parent.mkdir(); helper.write_text('adopted')
            with self.assertRaisesRegex(ValueError, 'one complete build manifest'): check_menu_text_storage(root, {'artifacts': {}})
            path = root / 'build/matching/current/build.json'; path.parent.mkdir(parents=True); path.write_text('{}')
            report = {'artifacts': {path.relative_to(root).as_posix(): sha(path.read_bytes())}}
            with patch.object(text, 'validate', return_value={}): check_menu_text_storage(root, report)
            path.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError, 'differs from comparison'): check_menu_text_storage(root, report)

    def test_authentic_data_does_not_certify_complete_consumers(self):
        result = text.validate()
        self.assertEqual(result['initialized_bytes'], 32)
        self.assertFalse(result['compiled'])
        self.assertFalse(result['function_match_certified'])
        self.assertFalse(result['exact_executable_equality'])


if __name__ == '__main__':
    unittest.main()
