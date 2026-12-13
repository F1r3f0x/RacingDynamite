"""Adversarial storage, x87 dependency and linked-operand checks."""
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
import menu_rotation_numeric as rotation
from matching_core import sha
from workflow import check_menu_rotation_numeric


def fixture(extra=b''):
    pair, center = (rotation.VALUES[n][1] for n in (rotation.PAIR, rotation.CENTER))
    data = bytes(8) + pair + bytes(8) + center + bytes(8)
    symbols = {0: dict(name=rotation.PAIR, section=1, value=8, storage=2, type=0),
               1: dict(name=rotation.CENTER, section=1, value=32, storage=2, type=0),
               2: dict(name='_g_menuWaveCoefficients', section=1, value=0, storage=2, type=0),
               3: dict(name='_g_menuTickCoefficients', section=1, value=40, storage=2, type=0)}
    code, refs = bytearray(), []
    def operand(opcode, name, addend=0, kind=6):
        code.extend(opcode)
        refs.append((len(code), name, kind))
        code.extend(struct.pack('<I', addend))
    for index in range(9):
        operand(b'\xdd\x05', rotation.DELTA)
        operand(b'\xdc\x0d', rotation.PAIR)
        if index == 0:
            code.extend(extra)
        if index >= 5:
            # An unrelated wave sits above the live product, then is popped.
            code.extend(b'\xdb\x04\x24\xd9\xfe\xdd\x5c\x24\x08')
        operand(b'\xdc\x0d', rotation.CENTER if index >= 7 else rotation.PAIR, 0 if index >= 7 else 8)
        operand(b'\xe8', rotation.HELPER, kind=20)
    for _ in range(4):
        operand(b'\xe8', rotation.HELPER, kind=20)
    return SimpleNamespace(symbols=symbols, sections=[dict(flags=0x40400040, size=len(data), data=data, relocations=[])],
                           function=lambda name: (bytes(code), refs))


class MenuRotationNumericTests(unittest.TestCase):
    def test_two_independent_regions_and_nine_unspilled_dependencies(self):
        coff = fixture()
        found, _ = rotation.compiled_storage(coff)
        self.assertEqual(found[rotation.CENTER]['value'] - found[rotation.PAIR]['value'], 24)
        self.assertEqual(rotation.compiled_consumers(coff), dict(pairs=9, numeric_reads=18, direct_conversions=5))

    def test_every_initializer_byte_is_checked(self):
        for offset in [*range(8, 24), *range(32, 40)]:
            coff = fixture(); data = bytearray(coff.sections[0]['data']); data[offset] ^= 1
            coff.sections[0]['data'] = bytes(data)
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                rotation.compiled_storage(coff)

    def test_storage_ownership_permissions_and_extent_fail_closed(self):
        for fault in ['missing', 'duplicate', 'private', 'common', 'foreign', 'writable', 'code', 'comdat', 'pointer', 'truncated', 'negative']:
            coff = fixture()
            if fault == 'missing': del coff.symbols[0]
            elif fault == 'duplicate': coff.symbols[4] = dict(coff.symbols[0])
            elif fault == 'private': coff.symbols[0]['storage'] = 3
            elif fault == 'common': coff.symbols[0]['section'] = 0
            elif fault == 'foreign': coff.symbols[4] = dict(coff.symbols[0], name='_foreign', value=16)
            elif fault == 'writable': coff.sections[0]['flags'] |= 0x80000000
            elif fault == 'code': coff.sections[0]['flags'] |= 0x20000020
            elif fault == 'comdat': coff.sections[0]['flags'] |= 0x1000
            elif fault == 'pointer': coff.sections[0]['relocations'] = [(8, '_pointer', 6)]
            elif fault == 'negative': coff.symbols[0]['value'] = -1
            else: coff.sections[0]['data'] = coff.sections[0]['data'][:-1]
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                rotation.compiled_storage(coff)

    def test_operand_precision_kind_field_order_and_helper_are_checked(self):
        for fault in ['float', 'kind', 'addend', 'missing', 'load', 'delta', 'helper']:
            coff = fixture(); code, refs = coff.function(rotation.BODY); code, refs = bytearray(code), list(refs)
            offset, name, kind = refs[1]
            if fault == 'float': code[offset - 2] = 0xd8
            elif fault == 'kind': refs[1] = offset, name, 20
            elif fault == 'addend': struct.pack_into('<I', code, offset, 8)
            elif fault == 'missing': refs.pop(1)
            elif fault == 'load': code[offset - 2:offset] = b'\xdd\x05'
            elif fault == 'delta': refs[0] = refs[0][0], '_other', 6
            else: refs[3] = refs[3][0], '_fake_conversion', 20
            coff.function = lambda name: (bytes(code), refs)
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                rotation.compiled_consumers(coff)

    def test_hidden_spills_arithmetic_and_control_transfers_are_rejected(self):
        for extra in [b'\xdd\x14\x24', b'\xdd\x1c\x24', b'\xd9\xfe', b'\xeb\x00', b'\xe8\0\0\0\0']:
            with self.subTest(extra=extra.hex()), self.assertRaises(ValueError):
                rotation.compiled_consumers(fixture(extra))

    def test_wrong_stack_value_cannot_reach_second_multiply(self):
        with self.assertRaisesRegex(ValueError, 'Second multiply'):
            rotation.compiled_consumers(fixture(b'\xdd\x04\x24'))

    def test_link_checks_full_contribution_all_calls_and_numeric_operands(self):
        coff = fixture(); code, refs = coff.function(rotation.BODY)
        symbols = {s['name']: dict(address=0x480000 + s['value'], owner='menu.obj', function=False) for s in coff.symbols.values()}
        symbols.update({rotation.BODY: dict(address=0x410000, owner='menu.obj', function=True),
                        rotation.HELPER: dict(address=0x460000, owner='crt_float_to_integer.obj', function=True),
                        rotation.DELTA: dict(address=0x500000, owner='zero-fill.obj', function=False)})
        actual = bytearray(code)
        for offset, name, kind in refs:
            value = symbols[name]['address'] + struct.unpack_from('<I', code, offset)[0]
            if kind == 20: value -= symbols[rotation.BODY]['address'] + offset + 4
            struct.pack_into('<I', actual, offset, value & 0xffffffff)
        helper = bytes(39)
        image = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000),
                                get_data=lambda rva, size: helper if rva == 0x60000 else bytes(actual))
        with patch.object(rotation, 'authenticate'), patch.object(rotation.pefile, 'PE', return_value=image), \
                patch.object(rotation, 'HELPER_HASH', sha(helper)), \
                patch.object(rotation, 'readonly', return_value=coff.sections[0]['data']) as read:
            proof = rotation.verify_linked(b'original', b'linked', coff, symbols)
            self.assertEqual(proof['actual_operands'], len(refs))
            self.assertFalse(proof['function_match_certified'])
            for offset, _, _ in refs:
                actual[offset] ^= 1
                with self.subTest(offset=offset), self.assertRaisesRegex(ValueError, 'operand differs'):
                    rotation.verify_linked(b'o', b'l', coff, symbols)
                actual[offset] ^= 1
            damaged = deepcopy(symbols); damaged[rotation.CENTER]['address'] += 8
            with self.assertRaises(ValueError): rotation.verify_linked(b'o', b'l', coff, damaged)
            damaged = deepcopy(symbols); damaged[rotation.HELPER]['owner'] = 'replacement.obj'
            with self.assertRaises(ValueError): rotation.verify_linked(b'o', b'l', coff, damaged)
            vendor = deepcopy(symbols); vendor[rotation.HELPER]['owner'] = 'LIBC:ftol.obj'
            with self.assertRaises(ValueError): rotation.verify_linked(b'o', b'l', coff, vendor)
            proof = rotation.verify_linked(b'o', b'l', coff, vendor, helper_owner='LIBC:ftol.obj')
            self.assertEqual(proof['conversion_owner'], 'LIBC:ftol.obj')
            self.assertEqual(proof['actual_operands'], len(refs))
            helper = bytes(38) + b'\1'
            with self.assertRaisesRegex(ValueError, 'ownership or helper'):
                rotation.verify_linked(b'o', b'l', coff, vendor, helper_owner='LIBC:ftol.obj')
            helper = bytes(39)
            read.return_value = bytes(len(coff.sections[0]['data']))
            with self.assertRaisesRegex(ValueError, 'Complete linked'):
                rotation.verify_linked(b'o', b'l', coff, symbols)

    def test_gate_rejects_recipe_removal_incomplete_and_changed_manifest(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary); config = root / 'decomp/matching.json'; config.parent.mkdir()
            config.write_text(json.dumps(dict(global_symbols={rotation.PAIR: {}})))
            with self.assertRaisesRegex(ValueError, 'recipe is missing'):
                check_menu_rotation_numeric(root, {'artifacts': {}})
            helper = root / 'tools/menu_rotation_numeric.py'; helper.parent.mkdir(); helper.write_text('adopted')
            with self.assertRaisesRegex(ValueError, 'one complete build manifest'):
                check_menu_rotation_numeric(root, {'artifacts': {}})
            path = root / 'build/matching/current/build.json'; path.parent.mkdir(parents=True); path.write_text('{}')
            report = {'artifacts': {path.relative_to(root).as_posix(): sha(path.read_bytes())}}
            with patch.object(rotation, 'validate', return_value={}) as validate:
                check_menu_rotation_numeric(root, report)
                validate.assert_called_once_with(root, manifest_path=path)
            path.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError, 'differs from comparison'):
                check_menu_rotation_numeric(root, report)

    def test_original_numeric_proof_does_not_certify_differing_frame(self):
        proof = rotation.validate()
        self.assertEqual(proof['native_pairs'], 10)
        self.assertEqual(proof['native_numeric_reads'], 20)
        self.assertFalse(proof['compiled'])
        self.assertFalse(proof['function_match_certified'])
        self.assertFalse(proof['exact_executable_equality'])


if __name__ == '__main__':
    unittest.main()
