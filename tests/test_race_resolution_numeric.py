"""Reject folded/reordered factors, skipped mode reads and stale link evidence."""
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
import race_resolution_numeric as rain
from matching_core import sha
from workflow import check_race_resolution_numeric


def fixture():
    data = bytes(8) + rain.render() + bytes(8)
    symbols = {0: dict(name=rain.SPAN, value=8, section=1, type=0, storage=3),
               1: dict(name=rain.ANCHORS[0], value=0, section=1, type=0, storage=2),
               2: dict(name=rain.ANCHORS[1], value=24, section=1, type=0, storage=2)}
    code, refs = bytearray(), []
    for _ in range(3):
        refs.append((len(code) + 1, rain.MODE, 6)); code += b'\xa1' + bytes(4)
        for _ in range(3):
            refs.append((len(code) + 1, rain.CONFIG, 6)); code += b'\xa1' + bytes(4)
        for addend in [0, 8]:
            refs.append((len(code) + 2, rain.SPAN, 6)); code += b'\xdc\x0d' + struct.pack('<I', addend)
        refs.append((len(code) + 1, rain.PALETTE, 20)); code += b'\xe8' + bytes(4)
    for name in [rain.HEIGHT, rain.WIDTH]:
        refs.append((len(code) + 1, name, 6)); code += b'\xa1' + bytes(4)
    refs.append((len(code) + 1, rain.CONFIGURE, 20)); code += b'\xe8' + bytes(4)
    for name in [rain.WIDTH, rain.HEIGHT]:
        refs.append((len(code) + 1, name, 6)); code += b'\xa1' + bytes(4)
    code += b'\xc3'
    return SimpleNamespace(symbols=symbols,
                           sections=[dict(data=data, size=len(data), flags=0x40400040, relocations=[])],
                           function=lambda name: (bytes(code), refs))


class RaceResolutionNumericTests(unittest.TestCase):
    def test_pair_and_three_independent_paths(self):
        coff = fixture()
        first, _ = rain.compiled_storage(coff)
        self.assertEqual(first['value'], 8)
        self.assertEqual(struct.unpack('<2d', rain.render()), (0.02, 0.5))
        self.assertEqual(rain.compiled_consumers(coff), dict(numeric_reads=6, mode_reads=3, palette_paths=3,
                                                          config_pointer_reads=9, dimension_reads=4))

    def test_numeric_or_opaque_storage_changes_rejected(self):
        for offset in range(8, 24):
            coff = fixture(); data = bytearray(coff.sections[0]['data']); data[offset] ^= 1
            coff.sections[0]['data'] = bytes(data)
            with self.subTest(offset=offset), self.assertRaises(ValueError): rain.compiled_storage(coff)
        for fault in ['public', 'duplicate', 'foreign', 'incomplete', 'pointer', 'writable', 'comdat']:
            coff = fixture()
            if fault == 'public': coff.symbols[0]['storage'] = 2
            elif fault == 'duplicate': coff.symbols[3] = dict(coff.symbols[0])
            elif fault == 'foreign': coff.symbols[3] = dict(coff.symbols[0], name='_foreign')
            elif fault == 'incomplete': coff.sections[0]['size'] += 1
            elif fault == 'pointer': coff.sections[0]['relocations'] = [(8, '_pointer', 6)]
            elif fault == 'writable': coff.sections[0]['flags'] |= 0x80000000
            else: coff.sections[0]['flags'] |= 0x1000
            with self.subTest(fault=fault), self.assertRaises(ValueError): rain.compiled_storage(coff)

    def test_folded_wrong_precision_order_or_opcode_rejected(self):
        for fault in ['addend', 'precision', 'opcode', 'kind', 'missing', 'mode_missing', 'palette_missing']:
            coff = fixture(); code, refs = coff.function(rain.BODY); code, refs = bytearray(code), list(refs)
            index = next(i for i, (_, name, _) in enumerate(refs) if name == rain.SPAN)
            offset, name, kind = refs[index]
            if fault == 'addend': struct.pack_into('<I', code, offset, 8)
            elif fault == 'precision': code[offset - 2] = 0xd8
            elif fault == 'opcode': code[offset - 1] = 0x05
            elif fault == 'kind': refs[index] = offset, name, 20
            elif fault == 'missing': refs.pop(index)
            elif fault == 'mode_missing': refs.pop(0)
            else: refs.pop(next(i for i, (_, name, _) in enumerate(refs) if name == rain.PALETTE))
            coff.function = lambda name: (bytes(code), refs)
            with self.subTest(fault=fault), self.assertRaises(ValueError): rain.compiled_consumers(coff)

    def test_spill_or_branch_between_multiplications_rejected(self):
        for inserted in [b'\xdd\x1c\x24', b'\xeb\x00']:
            coff = fixture(); code, refs = coff.function(rain.BODY)
            point = next(o for o, n, _ in refs if n == rain.SPAN) + 4
            code = code[:point] + inserted + code[point:]
            refs = [(o + (len(inserted) if o >= point else 0), n, k) for o, n, k in refs]
            coff.function = lambda name: (code, refs)
            with self.assertRaisesRegex(ValueError, 'spill, reorder'): rain.compiled_consumers(coff)

    def test_else_path_skipping_next_mode_read_rejected(self):
        coff = fixture(); code, refs = coff.function(rain.BODY)
        # Insert a branch after the first palette call that skips the next
        # mode read, retaining a syntactically valid call fixture.
        point = next(o for o, n, _ in refs if n == rain.PALETTE) + 4
        code = code[:point] + b'\xeb\x05' + code[point:]
        refs = [(o + (2 if o >= point else 0), n, k) for o, n, k in refs]
        coff.function = lambda name: (code, refs)
        with self.assertRaises(ValueError): rain.compiled_consumers(coff)

    def test_link_requires_two_owned_anchors_and_actual_operands(self):
        coff = fixture(); code, refs = coff.function(rain.BODY); linked = bytearray(code)
        addresses = {rain.CONFIG: 0x550000, rain.WIDTH: 0x550004, rain.HEIGHT: 0x550008}
        for offset, name, _ in refs:
            if name == rain.SPAN: struct.pack_into('<I', linked, offset, 0x480008 + struct.unpack_from('<I', code, offset)[0])
            elif name in addresses: struct.pack_into('<I', linked, offset, addresses[name])
        symbols = {rain.ANCHORS[0]: dict(address=0x480000, owner='race.obj', function=False),
                   rain.ANCHORS[1]: dict(address=0x480018, owner='race.obj', function=False),
                   rain.BODY: dict(address=0x43dea0, owner='race.obj', function=True)}
        symbols.update({name: dict(address=address, owner='windows_zero_fill.obj', function=False)
                        for name, address in addresses.items()})
        image = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000),
                                get_data=lambda rva, size: bytes(linked))
        with patch.object(rain, 'authenticate'), patch.object(rain.pefile, 'PE', return_value=image), \
                patch.object(rain, 'linked_error_text', return_value={}), \
                patch.object(rain, 'readonly', return_value=coff.sections[0]['data']) as read:
            result = rain.verify_linked(b'o', b'l', coff, symbols)
            self.assertEqual(result['linked_rva'], 0x80008)
            read.assert_called_once_with(image, 0x80000, 32)
            wrong = deepcopy(symbols); wrong[rain.ANCHORS[1]]['address'] += 1
            with self.assertRaises(ValueError): rain.verify_linked(b'o', b'l', coff, wrong)
            offset = next(o for o, n, _ in refs if n == rain.SPAN)
            linked[offset] ^= 1
            with self.assertRaisesRegex(ValueError, 'operand differs'): rain.verify_linked(b'o', b'l', coff, symbols)
            linked[offset] ^= 1; read.return_value = bytes(32)
            with self.assertRaisesRegex(ValueError, 'Complete linked'): rain.verify_linked(b'o', b'l', coff, symbols)

    def test_error_text_requires_sole_writable_exact_storage(self):
        def storage():
            return SimpleNamespace(symbols={0: dict(name=rain.TEXT, value=4, section=1, type=0, storage=2)},
                                   sections=[dict(data=bytes(4)+rain.TEXT_BYTES, size=36,
                                                  flags=0xc0400040, relocations=[])])
        rain.error_text_storage(storage())
        for fault in ['value', 'readonly', 'code', 'pointer', 'foreign', 'duplicate', 'comdat', 'missing']:
            coff = storage()
            if fault == 'value': coff.sections[0]['data'] = bytes(36)
            elif fault == 'readonly': coff.sections[0]['flags'] &= ~0x80000000
            elif fault == 'code': coff.sections[0]['flags'] |= 0x20
            elif fault == 'pointer': coff.sections[0]['relocations'] = [(5, '_pointer', 6)]
            elif fault == 'foreign': coff.symbols[1] = dict(coff.symbols[0], name='_foreign', value=8)
            elif fault == 'duplicate': coff.symbols[1] = dict(coff.symbols[0])
            elif fault == 'comdat': coff.sections[0]['flags'] |= 0x1000
            else: coff.symbols.clear()
            with self.subTest(fault=fault), self.assertRaises(ValueError): rain.error_text_storage(coff)

    def test_error_text_checks_all_consumer_owners_and_pushes(self):
        for source, consumers in rain.TEXT_CONSUMERS.items():
            bodies = {name: (b'\x68'+bytes(4))*count+b'\xc3' for name, count in consumers.items()}
            refs = {name: [(1+5*i, rain.TEXT, 6) for i in range(count)] for name, count in consumers.items()}
            coff = SimpleNamespace(symbols={}, function=lambda name: (bodies[name], refs[name]))
            with patch.object(rain, 'function_symbols', return_value=[dict(name=n) for n in consumers]):
                self.assertEqual(rain.error_text_consumers(coff, source), consumers)
                with self.assertRaises(ValueError): rain.error_text_consumers(coff, 'foreign.c')
                name = next(iter(consumers)); code = bodies[name]
                for fault in ['missing', 'addend', 'opcode', 'kind', 'retired']:
                    saved = list(refs[name]); coff.symbols = {}; bodies[name] = code
                    if fault == 'missing': refs[name].pop()
                    elif fault == 'addend': bodies[name] = code[:1]+b'\x01'+code[2:]
                    elif fault == 'opcode': bodies[name] = b'\xb8'+code[1:]
                    elif fault == 'kind': refs[name][0] = (1, rain.TEXT, 20)
                    else: coff.symbols[0] = dict(section=1, name=rain.RETIRED_TEXT)
                    with self.subTest(fault=fault), self.assertRaises(ValueError): rain.error_text_consumers(coff, source)
                    refs[name] = saved

    def test_linked_error_text_requires_actual_owned_bytes(self):
        coff = SimpleNamespace(symbols={0: dict(name=rain.TEXT, value=0, section=1, type=0, storage=2)},
                               sections=[dict(data=rain.TEXT_BYTES, size=32, flags=0xc0400040, relocations=[])])
        section = SimpleNamespace(VirtualAddress=0x90000, SizeOfRawData=512, Characteristics=0xc0000040)
        data = bytearray(rain.TEXT_BYTES)
        image = SimpleNamespace(OPTIONAL_HEADER=SimpleNamespace(ImageBase=0x400000), sections=[section],
                                get_data=lambda rva, size: bytes(data) if rva == 0x90000 else b'')
        symbols = {rain.TEXT: dict(address=0x490000, owner='race.obj', function=False)}
        with patch.object(rain.pefile, 'PE', return_value=image):
            self.assertEqual(rain.linked_error_text(b'l', coff, symbols)['consumers'], 7)
            for fault in ['value', 'owner', 'address', 'readonly']:
                wrong = deepcopy(symbols); data[:] = rain.TEXT_BYTES; section.Characteristics = 0xc0000040
                if fault == 'value': data[0] ^= 1
                elif fault == 'owner': wrong[rain.TEXT]['owner'] = 'platform.obj'
                elif fault == 'address': wrong[rain.TEXT]['address'] += 1
                else: section.Characteristics &= ~0x80000000
                with self.subTest(fault=fault), self.assertRaises(ValueError): rain.linked_error_text(b'l', coff, wrong)

    def test_gate_requires_recipe_and_unchanged_manifest(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary); cfg = root / 'decomp/matching.json'; cfg.parent.mkdir()
            cfg.write_text(json.dumps(dict(global_symbols={rain.SPAN: {}})))
            with self.assertRaisesRegex(ValueError, 'recipe is missing'): check_race_resolution_numeric(root, {'artifacts': {}})
            helper = root / 'tools/race_resolution_numeric.py'; helper.parent.mkdir(); helper.write_text('adopted')
            with self.assertRaisesRegex(ValueError, 'one complete build'): check_race_resolution_numeric(root, {'artifacts': {}})
            path = root / 'build/matching/current/build.json'; path.parent.mkdir(parents=True); path.write_text('{}')
            report = {'artifacts': {path.relative_to(root).as_posix(): sha(path.read_bytes())}}
            with patch.object(rain, 'validate', return_value={}) as validate:
                check_race_resolution_numeric(root, report); validate.assert_called_once_with(root, manifest_path=path)
            path.write_text('{"changed":true}')
            with self.assertRaisesRegex(ValueError, 'differs from comparison'): check_race_resolution_numeric(root, report)

    def test_original_evidence_cannot_certify_function(self):
        result = rain.validate()
        self.assertEqual(result['numeric_reads'], 6)
        self.assertFalse(result['compiled'])
        self.assertFalse(result['function_match_certified'])
        self.assertFalse(result['exact_executable_equality'])

    def test_cached_or_misgrouped_config_reads_rejected(self):
        for fault in ['cached', 'wrong_group']:
            coff = fixture(); code, refs = coff.function(rain.BODY); refs = list(refs)
            indices = [i for i, (_, n, _) in enumerate(refs) if n == rain.CONFIG]
            if fault == 'cached': refs.pop(indices[0])
            else:
                o, _, k = refs[indices[0]]
                width = next(i for i, (_, name, _) in enumerate(refs) if name == rain.WIDTH)
                wo, _, wk = refs[width]
                # Keep all total counts, but move one config read from the
                # first mode to the third mode's pre-dispatch interval.
                refs[indices[0]], refs[width] = (o, rain.WIDTH, k), (wo, rain.CONFIG, wk)
            coff.function = lambda name: (code, refs)
            with self.subTest(fault=fault), self.assertRaises(ValueError): rain.compiled_consumers(coff)

    def test_pre_dispatch_dimensions_cannot_replace_post_dispatch_reads(self):
        coff = fixture(); code, refs = coff.function(rain.BODY)
        decoded = rain.decode(code)
        slots = {i.address + 1: i for i in decoded}
        reads = {name: [slots[o] for o, n, _ in refs if n == name]
                 for name in [rain.MODE, rain.CONFIG, rain.WIDTH, rain.HEIGHT]}
        # Counts remain intact, but the changed callback position makes both
        # dimension reads precede dispatch, reproducing a cached-value fault.
        call = SimpleNamespace(address=len(code) - 1)
        with self.assertRaisesRegex(ValueError, 'reread dimensions'):
            rain.state_paths(reads[rain.MODE], reads[rain.CONFIG], reads[rain.WIDTH], reads[rain.HEIGHT], [call])
