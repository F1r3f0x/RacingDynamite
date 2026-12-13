"""Adversarial checks for dispatcher data and actual linked operands."""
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
import game_state_numeric as state
from matching_core import sha
from workflow import check_game_state_numeric


def fixture():
    data = bytes(8) + state.render() + bytes(8)
    symbols = {0: dict(name=state.SPAN, value=8, section=1, type=0, storage=2)}
    opcodes = {'fcomp': b'\xdc\x1d', 'fld': b'\xdd\x05', 'fmul': b'\xdc\x0d'}
    code, refs = bytearray(), []
    for addend, mnemonic in state.COMPILED:
        refs.append((len(code) + 2, state.SPAN, 6))
        code += opcodes[mnemonic] + struct.pack('<I', addend)
    return SimpleNamespace(symbols=symbols,
                           sections=[dict(data=data, size=len(data), flags=0x40400040, relocations=[])],
                           function=lambda name: (bytes(code), refs))


class GameStateNumericTests(unittest.TestCase):
    def test_semantic_values_opaque_zero_and_native_separate_reads(self):
        coff = fixture()
        first, section = state.compiled_storage(coff)
        self.assertEqual(first['value'], 8)
        self.assertEqual(section['data'][16:24], bytes(8))
        self.assertEqual(struct.unpack('<d8x4d', state.render()), (1800.0, -1.0, .036, .45, .5))
        self.assertEqual(state.compiled_consumers(coff), 6)

    def test_all_fields_and_opaque_zero_corruption_rejected(self):
        for offset in range(8, 56):
            coff = fixture()
            data = bytearray(coff.sections[0]['data']); data[offset] ^= 1
            coff.sections[0]['data'] = bytes(data)
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                state.compiled_storage(coff)

    def test_storage_ownership_and_bounds_rejected(self):
        for fault in ['absent', 'duplicate', 'foreign', 'private', 'common', 'negative', 'extent']:
            coff = fixture()
            if fault == 'absent': coff.symbols.clear()
            elif fault == 'duplicate': coff.symbols[1] = dict(coff.symbols[0])
            elif fault == 'foreign': coff.symbols[1] = dict(coff.symbols[0], name='_foreign', value=16)
            elif fault == 'private': coff.symbols[0]['storage'] = 3
            elif fault == 'common': coff.symbols[0]['section'] = 0
            elif fault == 'negative': coff.symbols[0]['value'] = -1
            else: coff.symbols[0]['value'] = 24
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                state.compiled_storage(coff)

    def test_writable_code_comdat_pointer_or_truncated_storage_rejected(self):
        for key, value in [('flags', 0xc0400040), ('flags', 0x60400040),
                           ('flags', 0x40401040), ('flags', 0x404000c0),
                           ('size', 65), ('relocations', [(16, '_pointer', 6)])]:
            coff = fixture(); coff.sections[0][key] = value
            with self.subTest(key=key, value=value), self.assertRaises(ValueError):
                state.compiled_storage(coff)

    def test_operand_precision_addends_order_and_missing_read_rejected(self):
        for fault in ['float', 'addend', 'kind', 'missing', 'opcode', 'interior']:
            coff = fixture(); code, refs = coff.function(state.BODY)
            code, refs = bytearray(code), list(refs)
            offset, name, kind = refs[0]
            if fault == 'float': code[0] = 0xd8
            elif fault == 'addend': struct.pack_into('<I', code, offset, 16)
            elif fault == 'interior': struct.pack_into('<I', code, offset, 8)
            elif fault == 'kind': refs[0] = offset, name, 20
            elif fault == 'missing': refs.pop()
            else: code[1] = 0x0d
            coff.function = lambda name: (bytes(code), refs)
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                state.compiled_consumers(coff)

    def test_link_uses_source_owned_data_and_checks_each_actual_operand(self):
        coff = fixture(); code, refs = coff.function(state.BODY)
        linked_code = bytearray(code)
        symbols = {state.SPAN: dict(address=0x480008, owner='game_state.obj', function=False),
                   state.BODY: dict(address=0x4172b0, owner='game_state.obj', function=True)}
        for offset, _, _ in refs:
            struct.pack_into('<I', linked_code, offset, 0x480008 + struct.unpack_from('<I', code, offset)[0])
        image = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000),
                                get_data=lambda rva, size: bytes(linked_code))
        with patch.object(state, 'authenticate'), patch.object(state.pefile, 'PE', return_value=image), \
                patch.object(state, 'readonly', return_value=coff.sections[0]['data']) as read:
            proof = state.verify_linked(b'original', b'linked', coff, symbols)
            self.assertEqual(proof['linked_rva'], 0x80008)
            read.assert_called_once_with(image, 0x80000, 64)
            for name in [state.SPAN, state.BODY]:
                damaged = deepcopy(symbols); damaged[name]['owner'] = 'foreign.obj'
                with self.assertRaises(ValueError): state.verify_linked(b'o', b'l', coff, damaged)
            linked_code[refs[-1][0]] ^= 1
            with self.assertRaisesRegex(ValueError, 'operand differs'):
                state.verify_linked(b'o', b'l', coff, symbols)
            linked_code[refs[-1][0]] ^= 1
            read.return_value = bytes(64)
            with self.assertRaisesRegex(ValueError, 'Complete linked'):
                state.verify_linked(b'o', b'l', coff, symbols)

    def test_gate_cannot_lose_recipe_or_accept_changed_manifest(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            config = root / 'decomp/matching.json'; config.parent.mkdir()
            config.write_text(json.dumps(dict(global_symbols={state.SPAN: {}})))
            with self.assertRaisesRegex(ValueError, 'recipe is missing'):
                check_game_state_numeric(root, {'artifacts': {}})
            helper = root / 'tools/game_state_numeric.py'; helper.parent.mkdir(); helper.write_text('adopted')
            with self.assertRaisesRegex(ValueError, 'one complete build manifest'):
                check_game_state_numeric(root, {'artifacts': {}})
            path = root / 'build/matching/current/build.json'; path.parent.mkdir(parents=True); path.write_text('{}')
            report = {'artifacts': {path.relative_to(root).as_posix(): sha(path.read_bytes())}}
            with patch.object(state, 'validate', return_value={}) as validate:
                check_game_state_numeric(root, report)
                validate.assert_called_once_with(root, manifest_path=path)
            path.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError, 'differs from comparison'):
                check_game_state_numeric(root, report)

    def test_authenticated_evidence_does_not_certify_differing_function(self):
        result = state.validate()
        self.assertEqual(result['native_references'], 6)
        self.assertEqual(result['opaque_zero_bytes'], 8)
        self.assertFalse(result['compiled'])
        self.assertFalse(result['function_match_certified'])
        self.assertFalse(result['exact_executable_equality'])
