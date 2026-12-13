"""Reject incomplete, aliased, writable or incorrectly linked original GUID data."""
from copy import deepcopy
import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import input_guid_storage as guids
from matching_core import sha
from windows_tracking import load_target
from workflow import check_input_guids


def fixture():
    symbols = {i: dict(name=field[0], value=16 + i * 16, section=1,
                       type=0, storage=2, aux=b'') for i, field in enumerate(guids.FIELDS)}
    symbols[99] = dict(name='.rdata', value=0, section=1, type=0, storage=3, aux=bytes(18))
    data = bytes(16) + guids.render() + b'pre-existing-tail'
    return SimpleNamespace(symbols=symbols, sections=[dict(data=data, size=len(data),
                                                         flags=0x40400040, relocations=[])])


class InputGuidStorageTests(unittest.TestCase):
    def test_all_original_fields_and_existing_identities(self):
        original = load_target()[1]
        image = guids.authenticate(original)
        self.assertEqual(guids.readonly(image, 0x79448, 272), guids.render())
        self.assertEqual(guids.FIELDS[13][0], '_g_nativeKeyGuid')
        self.assertEqual(guids.FIELDS[16][0], '_g_nativeKeyboardDeviceGuid')
        self.assertEqual(guids.BASE + 13 * 16, 0x479518)
        result = guids.validate()
        self.assertEqual((result['records'], result['additional_original_bytes']), (17, 240))
        self.assertFalse(result['function_match_certified'])
        self.assertFalse(result['exact_executable_equality'])

    def test_every_original_record_and_its_zero_cell_are_checked(self):
        original = load_target()[1]
        image = guids.authenticate(original)
        offset = image.get_offset_from_rva(0x79448)
        for i in [16 * record + field for record in range(17) for field in (0, 15)]:
            bad = bytearray(original)
            bad[offset + i] ^= 1
            with self.subTest(byte=i), self.assertRaisesRegex(ValueError, 'Original input GUID'):
                guids.authenticate(bytes(bad))

    def test_complete_typed_span_with_preexisting_source_tail(self):
        first, section = guids.compiled_storage(fixture())
        self.assertEqual(first['value'], 16)
        self.assertEqual(section['data'][16:288], guids.render())
        self.assertTrue(section['data'].endswith(b'pre-existing-tail'))

    def test_every_compiled_byte_is_checked(self):
        for i in range(guids.SIZE):
            coff = fixture()
            data = bytearray(coff.sections[0]['data'])
            data[16 + i] ^= 1
            coff.sections[0]['data'] = bytes(data)
            with self.subTest(byte=i), self.assertRaises(ValueError):
                guids.compiled_storage(coff)

    def test_missing_duplicate_reordered_alias_or_foreign_owner_rejected(self):
        for i in range(17):
            for fault in ('missing', 'duplicate', 'offset', 'section', 'type', 'storage'):
                coff = fixture()
                if fault == 'missing': del coff.symbols[i]
                elif fault == 'duplicate': coff.symbols[98] = deepcopy(coff.symbols[i])
                else: coff.symbols[i][fault if fault != 'offset' else 'value'] += 1
                with self.subTest(record=i, fault=fault), self.assertRaises(ValueError):
                    guids.compiled_storage(coff)
        coff = fixture()
        coff.symbols[98] = dict(coff.symbols[0], name='_alias')
        with self.assertRaisesRegex(ValueError, 'Foreign storage'):
            guids.compiled_storage(coff)

    def test_incomplete_writable_executable_comdat_and_relocated_storage_rejected(self):
        for key, value in [('flags', 0xc0400040), ('flags', 0x60400040),
                           ('flags', 0x40401040), ('flags', 0x40400060),
                           ('flags', 0x404000c0), ('size', 999),
                           ('relocations', [(16, '_foreign', 6)])]:
            coff = fixture()
            coff.sections[0][key] = value
            with self.subTest(key=key, value=value), self.assertRaises(ValueError):
                guids.compiled_storage(coff)

    def test_pe_readonly_bounds_and_overlapping_fixups(self):
        section = SimpleNamespace(Characteristics=0x40000040, VirtualAddress=0x79000,
                                  SizeOfRawData=0x1000, Misc_VirtualSize=0x1000)
        image = SimpleNamespace(get_section_by_rva=lambda rva: section,
                                get_data=lambda rva, size: bytes(size),
                                parse_data_directories=lambda **kwargs: None,
                                DIRECTORY_ENTRY_BASERELOC=[])
        self.assertEqual(guids.readonly(image, 0x79448, 272), bytes(272))
        for attr, value in [('Characteristics', 0xc0000040), ('Characteristics', 0x60000040),
                            ('SizeOfRawData', 0x500), ('Misc_VirtualSize', 0x500),
                            ('VirtualAddress', 0x79449)]:
            saved = getattr(section, attr)
            setattr(section, attr, value)
            with self.subTest(attr=attr), self.assertRaises(ValueError):
                guids.readonly(image, 0x79448, 272)
            setattr(section, attr, saved)
        for rva in (0x79445, 0x79448, 0x79557):
            image.DIRECTORY_ENTRY_BASERELOC = [SimpleNamespace(entries=[SimpleNamespace(type=3, rva=rva)])]
            with self.subTest(rva=rva), self.assertRaisesRegex(ValueError, 'fixup'):
                guids.readonly(image, 0x79448, 272)
        image.DIRECTORY_ENTRY_BASERELOC = [SimpleNamespace(entries=[SimpleNamespace(type=0, rva=0x79448)])]
        guids.readonly(image, 0x79448, 272)

    def test_link_checks_all_identities_and_complete_source_contribution(self):
        coff = fixture()
        symbols = {field[0]: dict(address=0x480010 + i * 16, owner='input.obj', function=False)
                   for i, field in enumerate(guids.FIELDS)}
        image = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000))
        with patch.object(guids, 'authenticate'), patch.object(guids.pefile, 'PE', return_value=image), \
                patch.object(guids, 'readonly', return_value=coff.sections[0]['data']) as read:
            result = guids.verify_linked(b'original', b'linked', coff, symbols)
            self.assertEqual(result['linked_rva'], 0x80010)
            self.assertFalse(result['full_original_contribution_layout_certified'])
            read.assert_called_once_with(image, 0x80000, len(coff.sections[0]['data']))
            for name in symbols:
                for fault, value in [('address', symbols[name]['address'] + 1),
                                      ('owner', 'LIBC:guid.obj'), ('function', True)]:
                    bad = deepcopy(symbols)
                    bad[name][fault] = value
                    with self.subTest(name=name, fault=fault), self.assertRaises(ValueError):
                        guids.verify_linked(b'original', b'linked', coff, bad)
            # Even corruption outside the GUID span in the existing numeric tail fails.
            read.return_value = coff.sections[0]['data'][:-1] + b'X'
            with self.assertRaisesRegex(ValueError, 'Complete linked'):
                guids.verify_linked(b'original', b'linked', coff, symbols)

    def test_gate_requires_recipe_and_hash_bound_manifest(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            config = root / 'decomp/matching.json'
            config.parent.mkdir()
            config.write_text(json.dumps(dict(global_symbols={guids.FIELDS[0][0]: {}})))
            with self.assertRaisesRegex(ValueError, 'recipe is missing'):
                check_input_guids(root, {'artifacts': {}})
            helper = root / 'tools/input_guid_storage.py'
            helper.parent.mkdir()
            helper.write_text('adopted')
            with self.assertRaisesRegex(ValueError, 'one complete build manifest'):
                check_input_guids(root, {'artifacts': {}})
            path = root / 'build/matching/current/build.json'
            path.parent.mkdir(parents=True)
            path.write_text('{}')
            report = {'artifacts': {path.relative_to(root).as_posix(): sha(path.read_bytes())}}
            with patch.object(guids, 'validate', return_value={}) as validate:
                check_input_guids(root, report)
                validate.assert_called_once_with(root, manifest_path=path)
            path.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError, 'differs from comparison'):
                check_input_guids(root, report)

    def test_manifest_requires_fresh_complete_owners_hashes_and_single_definition(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / 'decomp').mkdir()
            (root / 'decomp/toolchain.lock.json').write_bytes(b'locked compiler')
            evidence = root / guids.EVIDENCE
            evidence.parent.mkdir(parents=True)
            evidence.write_text('authenticated evidence')
            config = {'global_symbols': {field[0]: dict(va=guids.BASE + 16 * i, evidence=guids.EVIDENCE)
                                         for i, field in enumerate(guids.FIELDS)}}
            config_path = root / 'decomp/matching.json'
            config_path.write_text(json.dumps(config))
            path = root / 'build/matching/current/build.json'
            path.parent.mkdir(parents=True)
            objects = {}
            for source, payload in [(guids.SOURCE, b'input owner'), ('decomp/src/other.c', b'other owner')]:
                obj = path.parent / (Path(source).stem + '.obj')
                obj.write_bytes(payload)
                objects[source] = dict(object=obj.relative_to(root).as_posix(), sha256=sha(payload), exit_code=0)
            manifest = dict(objects=objects, inputs={'context': 'unchanged'},
                            toolchain_lock=sha((root / 'decomp/toolchain.lock.json').read_bytes()))
            def write(data):
                path.write_text(json.dumps(data))
            write(manifest)
            inventory = [dict(source_path=s, analysis_stage='reconstructed') for s in objects]
            other = SimpleNamespace(symbols={})
            with patch.object(guids, 'load_target', return_value=({}, b'original')), \
                    patch.object(guids, 'authenticate'), \
                    patch.object(guids, 'input_hashes', return_value={'context': 'unchanged'}), \
                    patch.object(guids, 'inventory', return_value=inventory), \
                    patch.object(guids, 'Coff', side_effect=lambda data: fixture() if data == b'input owner' else other):
                self.assertTrue(guids.validate(root, path)['compiled'])
                for key, value in [('inputs', {}), ('toolchain_lock', 'unlocked'),
                                   ('objects', {guids.SOURCE: objects[guids.SOURCE]})]:
                    damaged = dict(manifest, **{key: value})
                    write(damaged)
                    with self.subTest(fault=key), self.assertRaises(ValueError):
                        guids.validate(root, path)
                for key, value in [('sha256', 'changed'), ('exit_code', 1)]:
                    damaged = deepcopy(manifest)
                    damaged['objects']['decomp/src/other.c'][key] = value
                    write(damaged)
                    with self.subTest(fault=key), self.assertRaises(ValueError):
                        guids.validate(root, path)
                write(manifest)
                other.symbols[0] = fixture().symbols[0]
                with self.assertRaisesRegex(ValueError, 'Foreign owner'):
                    guids.validate(root, path)
                other.symbols.clear()
                config['global_symbols'][guids.FIELDS[-1][0]]['va'] += 1
                config_path.write_text(json.dumps(config))
                with self.assertRaisesRegex(ValueError, 'correspondence/evidence'):
                    guids.validate(root, path)
