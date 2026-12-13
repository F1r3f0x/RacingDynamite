"""Fail closed on private numeric placement, operands and linked provenance."""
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
import spatial_sound_storage as spatial
from matching_core import sha
from workflow import check_spatial_numeric


def fixture():
    data = bytes(16) + spatial.render() + bytes(8) + struct.pack('<d', 120.0)
    fields = [(n, 16 + off, 3) for n, off in spatial.FIELDS]
    fields += [(spatial.TIMER, 56, 3), (spatial.ANCHORS[0], 0, 2), (spatial.ANCHORS[1], 48, 2)]
    symbols = {i: dict(name=n, value=v, storage=s, section=1, type=0)
               for i, (n, v, s) in enumerate(fields)}
    # Synthetic x87 operand fixtures; no production code is emitted by tests.
    opcodes = {'fcom': b'\xdc\x15', 'fmul': b'\xdc\x0d', 'fld': b'\xdd\x05',
               'fsubr': b'\xdc\x2d', 'fcomp': b'\xdc\x1d'}
    code, refs = bytearray(), []
    for (name, opcode), count in spatial.EXPECTED.items():
        for _ in range(count):
            refs.append((len(code) + 2, name, 6))
            code += opcodes[opcode] + bytes(4)
    return SimpleNamespace(symbols=symbols,
                           sections=[dict(data=data, size=len(data), flags=0x40400040, relocations=[])],
                           function=lambda name: (bytes(code), refs))


class SpatialSoundStorageTests(unittest.TestCase):
    def test_semantic_layout_and_all_native_operand_kinds(self):
        coff = fixture()
        first, section, timer = spatial.compiled_storage(coff)
        self.assertEqual(first['value'], 16)
        self.assertEqual(timer['value'], 56)
        self.assertEqual(struct.unpack('<4d', section['data'][16:48]), (0.0, 0.8, 1500.0, 1.0 / 1500.0))
        self.assertEqual(spatial.compiled_consumers(coff), 13)

    def test_layout_initializer_and_timer_corruption_rejected(self):
        for offset in [16, 23, 24, 31, 32, 39, 40, 47, 56, 63]:
            coff = fixture()
            data = bytearray(coff.sections[0]['data'])
            data[offset] ^= 0x80
            coff.sections[0]['data'] = bytes(data)
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                spatial.compiled_storage(coff)
        coff = fixture()
        coff.symbols[1]['value'], coff.symbols[2]['value'] = coff.symbols[2]['value'], coff.symbols[1]['value']
        with self.assertRaises(ValueError):
            spatial.compiled_storage(coff)

    def test_incomplete_writable_code_comdat_or_pointer_storage_rejected(self):
        for flags in [0xc0400040, 0x60400040, 0x40400060, 0x40401040, 0x404000c0]:
            coff = fixture()
            coff.sections[0]['flags'] = flags
            with self.subTest(flags=flags), self.assertRaises(ValueError):
                spatial.compiled_storage(coff)
        for key, value in [('size', 65), ('relocations', [(0, '_foreign', 6)])]:
            coff = fixture()
            coff.sections[0][key] = value
            with self.subTest(key=key), self.assertRaises(ValueError):
                spatial.compiled_storage(coff)

    def test_private_ownership_missing_duplicate_and_foreign_labels_rejected(self):
        coff = fixture()
        cases = []
        absent = deepcopy(coff); del absent.symbols[0]; cases.append(absent)
        duplicate = deepcopy(coff); duplicate.symbols[99] = deepcopy(coff.symbols[0]); cases.append(duplicate)
        foreign = deepcopy(coff); foreign.symbols[99] = dict(coff.symbols[0], name='_foreign'); cases.append(foreign)
        public = deepcopy(coff); public.symbols[1]['storage'] = 2; cases.append(public)
        for item in cases:
            with self.assertRaises(ValueError):
                spatial.compiled_storage(item)

    def test_wrong_source_addend_kind_identity_and_opcode_rejected(self):
        for fault in ['addend', 'kind', 'identity', 'opcode', 'missing']:
            coff = fixture()
            code, refs = coff.function(spatial.BODY)
            code, refs = bytearray(code), list(refs)
            offset, name, kind = refs[0]
            if fault == 'addend': struct.pack_into('<I', code, offset, 8)
            elif fault == 'kind': refs[0] = offset, name, 20
            elif fault == 'identity': refs[0] = offset, '_unrelated', kind
            elif fault == 'opcode': code[1] = 0x0d
            else: refs.pop()
            coff.function = lambda name: (bytes(code), refs)
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                spatial.compiled_consumers(coff)

    def test_link_uses_two_source_owned_public_anchors_and_entire_contribution(self):
        coff = fixture()
        symbols = {name: dict(address=0x480000 + offset, owner='race.obj', function=False)
                   for name, offset in zip(spatial.ANCHORS, [0, 48])}
        image = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000))
        data = coff.sections[0]['data']
        with patch.object(spatial, 'authenticate'), patch.object(spatial.pefile, 'PE', return_value=image), \
                patch.object(spatial, 'readonly', return_value=data) as read:
            result = spatial.verify_linked(b'original', b'linked', coff, symbols)
            self.assertEqual(result['linked_rva'], 0x80010)
            read.assert_called_once_with(image, 0x80000, 64)
            for key, value in [('address', 0x480031), ('owner', 'unrelated.obj'), ('function', True)]:
                damaged = deepcopy(symbols)
                damaged[spatial.ANCHORS[1]][key] = value
                with self.subTest(key=key), self.assertRaises(ValueError):
                    spatial.verify_linked(b'original', b'linked', coff, damaged)
            read.return_value = bytes(64)
            with self.assertRaisesRegex(ValueError, 'Complete linked'):
                spatial.verify_linked(b'original', b'linked', coff, symbols)

    def test_gate_binds_manifest_and_cannot_lose_adopted_recipe(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            config = root / 'decomp/matching.json'; config.parent.mkdir()
            config.write_text(json.dumps(dict(global_symbols={spatial.FIELDS[0][0]: {}})))
            with self.assertRaisesRegex(ValueError, 'recipe is missing'):
                check_spatial_numeric(root, {'artifacts': {}})
            helper = root / 'tools/spatial_sound_storage.py'; helper.parent.mkdir(); helper.write_text('adopted')
            with self.assertRaisesRegex(ValueError, 'one complete build manifest'):
                check_spatial_numeric(root, {'artifacts': {}})
            path = root / 'build/matching/current/build.json'; path.parent.mkdir(parents=True); path.write_text('{}')
            report = {'artifacts': {path.relative_to(root).as_posix(): sha(path.read_bytes())}}
            with patch.object(spatial, 'validate', return_value={}) as validate:
                check_spatial_numeric(root, report)
                validate.assert_called_once_with(root, manifest_path=path)
            path.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError, 'differs from comparison'):
                check_spatial_numeric(root, report)

    def test_authentic_native_evidence_and_no_function_certification(self):
        result = spatial.validate()
        self.assertEqual(result['native_references'], 13)
        self.assertFalse(result['compiled'])
        self.assertFalse(result['function_match_certified'])
        self.assertFalse(result['exact_executable_equality'])
