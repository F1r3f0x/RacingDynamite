"""Independent private bindings must reject metadata, layout and code tampering."""
import copy
from pathlib import Path
import struct
import sys
import tempfile
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from linked_code import audit, verify_function, read_map
from linked_private import runtime_mapping, debug_symbols, bindings, public_symbol_schema, pe
from matching_core import Coff, sha

PRIVATE = '_private_const'
SOURCE = 'decomp/src/alpha.c'
FILENAME = 'Z:\\fixture\\alpha.c'
PAYLOAD = struct.pack('<II', 200, 123)


def symbol(name, value, section, kind, storage, strings, auxiliary=b''):
    if len(name) <= 8:
        key = name.encode().ljust(8, b'\0')
    else:
        offset = len(strings)
        strings.extend(name.encode() + b'\0')
        key = struct.pack('<II', 0, offset)
    return key + struct.pack('<IhHBB', value, section, kind, storage, len(auxiliary) // 18) + auxiliary


def object_bytes():
    strings = bytearray(b'\0' * 4)
    symbols = b''.join(symbol(n, v, s, t, c, strings) for n, v, s, t, c in
                       [('_test', 0, 1, 0x20, 2), (PRIVATE, 0, 2, 0, 3), ('_tail', 4, 2, 0, 3)])
    struct.pack_into('<I', strings, 0, len(strings))
    text = b'\xa1\0\0\0\0\xc3'
    raw = struct.pack('<HHIIIHH', 0x14c, 2, 0, 124, 3, 0, 0)
    raw += struct.pack('<8sIIIIIIHHI', b'.text', 0, 0, 6, 100, 114, 0, 1, 0, 0x60501020)
    raw += struct.pack('<8sIIIIIIHHI', b'.rdata', 0, 0, 8, 106, 0, 0, 0, 0, 0x40400040)
    return raw + text + PAYLOAD + struct.pack('<IIH', 1, 1, 6) + symbols + strings


def image_bytes(debug=False):
    prefix = 32 if debug else 0
    section_specs = [(b'.text', 0x1000, 6, 0x400, 0x60000020),
                     (b'.rdata', 0x2000, 64 + prefix, 0x600, 0x40000040),
                     (b'.data', 0x3000, 8, 0x800, 0xc0000040),
                     (b'.reloc', 0x4000, 24, 0xa00, 0x42000040)]
    strings = bytearray(b'\0' * 4)
    filename = (FILENAME.encode() + b'\0')
    auxiliary = filename.ljust((len(filename) + 17) // 18 * 18, b'\0')
    file_record = symbol('.file', 0, -2, 0, 103, strings, auxiliary)
    private_index = 1 + len(auxiliary) // 18
    symbols = file_record + b''.join(symbol(n, v, s, t, c, strings) for n, v, s, t, c in
                                    [(PRIVATE, 0x2000 + prefix, 2, 0, 3),
                                     ('_anchor', 0x2020 + prefix, 2, 0, 2),
                                     ('_test', 0x1000, 1, 0x20, 2)])
    struct.pack_into('<I', strings, 0, len(strings))
    count = len(symbols) // 18
    debug_payload = struct.pack('<8I', count, 32, 0, 32, 0x1000, 0x1200, 0x2000, 0x3200) + symbols + strings
    raw = bytearray(0xc00)
    raw[:2] = b'MZ'
    struct.pack_into('<I', raw, 0x3c, 0x80)
    raw[0x80:0x84] = b'PE\0\0'
    struct.pack_into('<HHIIIHH', raw, 0x84, 0x14c, 4, 1, 0xc20 if debug else 0,
                     count if debug else 0, 224, 0x102 if debug else 0x302)
    optional = 0x98
    struct.pack_into('<H', raw, optional, 0x10b)
    raw[optional + 2:optional + 4] = bytes([4, 20])
    for offset, value in [(4, 512), (8, 1536), (16, 0x1000), (20, 0x1000), (24, 0x2000),
                          (28, 0x400000), (32, 4096), (36, 512), (56, 0x5000), (60, 0x400),
                          (72, 0x100000), (76, 4096), (80, 0x100000), (84, 4096), (92, 16)]:
        struct.pack_into('<I', raw, optional + offset, value)
    for offset, value in [(40, 4), (48, 4), (68, 3)]:
        struct.pack_into('<H', raw, optional + offset, value)
    struct.pack_into('<II', raw, optional + 96 + 5 * 8, 0x4000, 24)
    if debug:
        struct.pack_into('<II', raw, optional + 96 + 6 * 8, 0x2000, 28)
    for i, (name, rva, size, pointer, flags) in enumerate(section_specs):
        struct.pack_into('<8sIIIIIIHHI', raw, optional + 224 + 40 * i,
                         name, size, rva, 512, pointer, 0, 0, 0, 0, flags)
    raw[0x400:0x406] = b'\xa1' + struct.pack('<I', 0x402000 + prefix) + b'\xc3'
    raw[0x600 + prefix:0x608 + prefix] = PAYLOAD
    struct.pack_into('<I', raw, 0x620 + prefix, 456)
    struct.pack_into('<II', raw, 0x800, 0x402020 + prefix, 0x11223344)
    raw[0xa00:0xa18] = (struct.pack('<IIHH', 0x1000, 12, 0x3001, 0) +
                       struct.pack('<IIHH', 0x3000, 12, 0x3000, 0))
    if debug:
        struct.pack_into('<IIHHIIII', raw, 0x600, 0, 1, 0, 0, 1, len(debug_payload), 0, 0xc00)
        raw.extend(debug_payload)
    link_map = (' 0001:00000000 _test 00401000 f alpha.obj\n' +
                f' 0002:{32 + prefix:08X} _anchor {0x402020 + prefix:08X} constant.obj\n')
    return bytes(raw), link_map, dict(private_record=0xc20 + private_index * 18, file_aux=0xc32,
                                     symbols=count, strings=0xc20 + count * 18)


class PrivateBindingTests(unittest.TestCase):
    def setUp(self):
        self.a, self.am, _ = image_bytes()
        self.b, self.bm, self.info = image_bytes(True)
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.obj = self.root / 'alpha.obj'
        self.obj.write_bytes(object_bytes())
        self.objects = {SOURCE: self.obj}
        self.paths = {SOURCE: FILENAME}
        self.requested = {SOURCE: {PRIVATE}}

    def mapping(self, a=None, b=None, am=None, bm=None):
        return runtime_mapping(self.a if a is None else a, self.am if am is None else am,
                               self.b if b is None else b, self.bm if bm is None else bm)

    def bind(self, records=None, a=None, b=None):
        left, right = self.a if a is None else a, self.b if b is None else b
        return bindings(self.objects, self.paths, left, right, self.mapping(a=left, b=right),
                        debug_symbols(right) if records is None else records, self.requested)

    def test_metadata_binding_closes_strict_full_code_check(self):
        mapping = self.mapping()
        self.assertEqual(mapping['readonly_displacement'], 32)
        self.assertEqual(mapping['highlow_relocations'], 2)
        private, debug_private, proof = self.bind()
        self.assertEqual(private, {SOURCE: {PRIVATE: 0x402000}})
        self.assertEqual(debug_private, {SOURCE: {PRIVATE: 0x402020}})
        self.assertEqual(proof[0]['complete_contribution_bytes'], 8)
        exe, linkmap = self.root / 'candidate.exe', self.root / 'link.map'
        exe.write_bytes(self.a)
        linkmap.write_text(self.am)
        self.assertEqual(audit(self.objects, exe, linkmap)['blocked_functions'], 1)
        result = audit(self.objects, exe, linkmap, private=private)
        self.assertEqual((result['retained_functions'], result['verified_functions'], result['blocked_functions']), (1, 1, 0))
        self.assertFalse(result['exact_executable_equality'])

    def test_opcode_data_and_operand_tampering_rejected(self):
        for index in (0x400, 0x401, 0x804):
            a = bytearray(self.a)
            a[index] ^= 1
            with self.subTest(index=index), self.assertRaisesRegex(ValueError, 'program bytes'):
                self.mapping(a=bytes(a))

    def test_missing_or_unknown_relocations_rejected(self):
        for value in (0, 0xa001):
            a = bytearray(self.a)
            struct.pack_into('<H', a, 0xa08, value)
            with self.subTest(value=value), self.assertRaises(ValueError):
                self.mapping(a=bytes(a))

    def test_duplicate_highlow_rejected(self):
        a = bytearray(self.a)
        struct.pack_into('<H', a, 0xa0a, 0x3001)
        with self.assertRaisesRegex(ValueError, 'duplicate'):
            self.mapping(a=bytes(a))

    def test_nonzero_debug_alignment_rejected(self):
        b = bytearray(self.b)
        b[0x61f] = 1
        with self.assertRaisesRegex(ValueError, 'alignment'):
            self.mapping(b=bytes(b))

    def test_unproved_displacement_rejected(self):
        b = bytearray(self.b)
        # Second section VirtualSize, independently of the metadata/public anchors.
        struct.pack_into('<I', b, 0x98 + 224 + 40 + 8, 97)
        with self.assertRaises(ValueError):
            self.mapping(b=bytes(b))

    def test_public_binding_movement_or_missing_symbol_rejected(self):
        for text in (self.bm.replace('00402040', '00402041'), self.bm.splitlines()[0]):
            with self.subTest(text=text), self.assertRaisesRegex(ValueError, 'public'):
                self.mapping(bm=text)

    def test_stored_code_padding_and_readonly_padding_are_checked(self):
        for index in (0x406, 0x640):
            a = bytearray(self.a)
            a[index] = 1
            with self.subTest(index=index), self.assertRaisesRegex(ValueError, 'alignment bytes'):
                self.mapping(a=bytes(a))

    def test_runtime_file_characteristics_rejected(self):
        b = bytearray(self.b)
        struct.pack_into('<H', b, 0x84 + 18, 0x2102)
        with self.assertRaisesRegex(ValueError, 'characteristics'):
            self.mapping(b=bytes(b))

    def test_debug_public_values_require_independent_map_agreement(self):
        records = debug_symbols(self.b)
        self.assertEqual(public_symbol_schema(records, pe(self.b), read_map(self.bm)), 2)
        next(r for r in records if r['name'] == '_test')['value'] += 1
        with self.assertRaisesRegex(ValueError, 'public value'):
            public_symbol_schema(records, pe(self.b), read_map(self.bm))

    def test_coff_header_directory_disagreement_rejected(self):
        b = bytearray(self.b)
        struct.pack_into('<I', b, 0x84 + 8, 0xc21)
        with self.assertRaisesRegex(ValueError, 'bounds disagree'):
            debug_symbols(bytes(b))

    def test_invalid_long_name_and_auxiliary_extent_rejected(self):
        for offset, fmt, value in ((self.info['private_record'] + 4, '<I', 999999), (0xc20 + 17, '<B', 255)):
            b = bytearray(self.b)
            struct.pack_into(fmt, b, offset, value)
            with self.subTest(offset=offset), self.assertRaises(ValueError):
                debug_symbols(bytes(b))

    def test_file_only_metadata_cannot_alias_a_program_contribution(self):
        b = bytearray(self.b)
        struct.pack_into('<I', b, 0x600 + 24, 0x400)
        with self.assertRaisesRegex(ValueError, 'overlaps program'):
            debug_symbols(bytes(b))

    def test_file_scope_chain_rejected(self):
        b = bytearray(self.b)
        struct.pack_into('<I', b, 0xc20 + 8, 1)  # Auxiliary record, not the next FILE.
        with self.assertRaisesRegex(ValueError, 'scope chain'):
            debug_symbols(bytes(b))

    def test_wrong_source_scope_or_missing_private_symbol_rejected(self):
        records = debug_symbols(self.b)
        private = next(r for r in records if r['name'] == PRIVATE)
        wrong = copy.deepcopy(records)
        next(r for r in wrong if r['name'] == PRIVATE)['owner'] = 'Z:\\fixture\\beta.c'
        for modified in (wrong, [r for r in records if r['name'] != PRIVATE], records + [dict(private)]):
            with self.subTest(records=len(modified)), self.assertRaisesRegex(ValueError, 'owner-scoped'):
                self.bind(records=modified)

    def test_full_contribution_checked_beyond_target_word(self):
        raw = bytearray(self.obj.read_bytes())
        raw[110] ^= 1  # The adjacent anchor word, outside the private scalar.
        self.obj.write_bytes(raw)
        with self.assertRaisesRegex(ValueError, 'Complete private numeric contribution'):
            self.bind()

    def test_mutable_or_nondata_input_cannot_be_private_numeric_proof(self):
        raw = bytearray(self.obj.read_bytes())
        struct.pack_into('<I', raw, 20 + 40 + 36, 0xc0400040)
        self.obj.write_bytes(raw)
        with self.assertRaisesRegex(ValueError, 'immutable numeric'):
            self.bind()


    def test_invalid_private_offset_rejected(self):
        raw = bytearray(self.obj.read_bytes())
        struct.pack_into('<I', raw, 124 + 18 + 8, 8)
        self.obj.write_bytes(raw)
        with self.assertRaisesRegex(ValueError, 'immutable numeric'):
            self.bind()

    def test_identical_values_are_disambiguated_by_source_scope(self):
        a, b = bytearray(self.a), bytearray(self.b)
        a[0x608:0x610] = PAYLOAD
        b[0x628:0x630] = PAYLOAD
        records = debug_symbols(bytes(b))
        private = next(r for r in records if r['name'] == PRIVATE)
        records.append(dict(private, owner='Z:\\fixture\\beta.c', value=private['value'] + 8))
        obj = self.root / 'beta.obj'
        obj.write_bytes(object_bytes())
        objects = {SOURCE: self.obj, 'decomp/src/beta.c': obj}
        paths = {SOURCE: FILENAME, 'decomp/src/beta.c': 'Z:\\fixture\\beta.c'}
        result, _, _ = bindings(objects, paths, bytes(a), bytes(b), self.mapping(a=bytes(a), b=bytes(b)),
                                records, {s: {PRIVATE} for s in objects})
        self.assertEqual(result[SOURCE][PRIVATE], 0x402000)
        self.assertEqual(result['decomp/src/beta.c'][PRIVATE], 0x402008)

    def test_same_input_contribution_cannot_be_split_between_equal_payloads(self):
        raw = bytearray(self.obj.read_bytes())
        raw[106:114] = bytes(8)
        self.obj.write_bytes(raw)
        a, b = bytearray(self.a), bytearray(self.b)
        a[0x600:0x610] = bytes(16)
        b[0x620:0x630] = bytes(16)
        records = debug_symbols(bytes(b))
        private = next(r for r in records if r['name'] == PRIVATE)
        records.append(dict(private, name='_tail', value=0x202c))
        with self.assertRaisesRegex(ValueError, 'contribution anchors'):
            bindings(self.objects, self.paths, bytes(a), bytes(b),
                     self.mapping(a=bytes(a), b=bytes(b)), records, {SOURCE: {PRIVATE, '_tail'}})

    def test_mapped_or_unknown_debug_metadata_rejected(self):
        for field, value in [(20, 0x2000), (12, 2)]:
            b = bytearray(self.b)
            struct.pack_into('<I', b, 0x600 + field, value)
            with self.subTest(field=field), self.assertRaises(ValueError):
                debug_symbols(bytes(b))

    def test_private_metadata_cannot_override_existing_public_binding(self):
        obj = Coff(self.obj.read_bytes())
        with self.assertRaisesRegex(ValueError, 'Conflicting'):
            verify_function(obj, '_test', b'\xa1' + struct.pack('<I', 0x402000) + b'\xc3',
                            0x401000, {PRIVATE: dict(address=0x402000)}, {}, {}, {PRIVATE: 0x402008})


if __name__ == '__main__':
    unittest.main()
