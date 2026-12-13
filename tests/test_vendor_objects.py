"""Whole runtime members cannot replace code/data with partial or stale evidence."""
from copy import deepcopy
import json
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace as NS
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from matching_core import sha
import vendor_objects as vendor

SOURCE = 'docs/library/crt_fixture.json'


def object_bytes():
    code = b'\xa1' + bytes(4) + b'\xc3'
    data = struct.pack('<I', 1)
    def symbol(name, section, kind, storage, aux=0):
        return name.encode().ljust(8, b'\0') + struct.pack('<IhHBB', 0, section, kind, storage, aux)
    def section(name, size, offset, relocs, count, flags):
        return name.ljust(8, b'\0') + struct.pack('<IIIIIIHHI', 0, 0, size, offset, relocs, 0, count, 0, flags)
    table = symbol('.file', -2, 0, 103, 1) + b'fixture.c'.ljust(18, b'\0')
    table += symbol('_test', 1, 32, 2) + symbol('_private', 2, 0, 3)
    return (struct.pack('<HHIIIHH', 0x14c, 2, 0, 120, 4, 0, 0) +
            section(b'.text', 6, 100, 110, 1, 0x60501020) +
            section(b'.data', 4, 106, 0, 0, 0xc0300040) +
            code + data + struct.pack('<IIH', 1, 3, 6) + table + struct.pack('<I', 4))


def archive(member, duplicate=False):
    header = b'fixture.obj/'.ljust(16) + b' '*32 + str(len(member)).encode().ljust(10) + b'`\n'
    entry = header + member + b'\n'*(len(member) % 2)
    return b'!<arch>\n' + entry*(2 if duplicate else 1)


class VendorObjectTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(); self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name); self.compiler = self.root/'compiler'
        for directory in ('decomp', 'docs/library', 'docs/ghidra', 'compiler/lib', 'build/matching/current'):
            (self.root/directory).mkdir(parents=True)
        (self.root/'docs/ghidra/evidence.md').write_text('Authenticated fixture evidence')
        self.member = object_bytes()
        self.recipe = dict(schema_version=1, library='lib/LIBC.LIB', source_file='fixture.c',
            library_sha256='', member_sha256=sha(self.member),
            functions=[dict(symbol='Crt_Test', coff_symbol='_test', rva=0x1080, byte_size=6, abi='cdecl uint32(void)')],
            data=[dict(coff_symbol='_private', va=0x402000, uint32=[1])], evidence='docs/ghidra/evidence.md')
        self.native_code = b'\xa1' + struct.pack('<I', 0x402000) + b'\xc3'
        self.native_data = struct.pack('<I', 1)
        self.image = NS(get_data=lambda rva, size: (self.native_code if rva == 0x1080 else
                        self.native_data if rva == 0x2000 else b'')[:size],
            get_section_by_rva=lambda rva: NS(Name=b'.data\0\0\0', Characteristics=0xc0000040))
        self.write_archive(archive(self.member))
        for target, value in [('toolchain', self.compiler), ('load_target', ({}, b'fixture original')),
                              ('pefile.PE', self.image)]:
            mock = patch('vendor_objects.'+target, return_value=value); mock.start(); self.addCleanup(mock.stop)

    def write_recipe(self):
        (self.root/SOURCE).write_text(json.dumps(self.recipe))

    def write_archive(self, raw):
        (self.compiler/'lib/LIBC.LIB').write_bytes(raw)
        self.recipe['library_sha256'] = sha(raw)
        (self.root/'decomp/toolchain.lock.json').write_text(json.dumps(dict(files={'lib/LIBC.LIB': sha(raw)})))
        self.write_recipe()

    def read(self):
        return vendor.read_recipe(self.root, SOURCE)

    def test_entire_member_is_extracted_without_compiling_or_editing_code(self):
        recipe, member, proof, symbols = self.read()
        self.assertEqual(member, self.member)
        self.assertEqual(proof['original_comparisons']['_test']['state'], 'relocation_match')
        self.assertEqual(symbols, {'_test': 0x401080, '_private': 0x402000})
        self.assertFalse(hasattr(vendor, 'materialize'))
        self.assertFalse(hasattr(vendor, 'validate_item'))

    def test_library_and_member_must_remain_locked_and_unique(self):
        (self.compiler/'lib/LIBC.LIB').write_bytes(b'changed')
        with self.assertRaisesRegex(ValueError, 'compiler lock'): self.read()
        self.write_archive(archive(self.member, duplicate=True))
        with self.assertRaisesRegex(ValueError, 'exactly once'): self.read()
        self.write_archive(archive(self.member)); self.recipe['member_sha256'] = '0'*64; self.write_recipe()
        with self.assertRaisesRegex(ValueError, 'exactly once'): self.read()

    def test_partial_functions_wrong_abi_shape_and_unknown_bindings_rejected(self):
        original = deepcopy(self.recipe)
        for fault in ('partial', 'function', 'abi', 'extra', 'missing_data'):
            self.recipe = deepcopy(original)
            if fault == 'partial': self.recipe['functions'][0]['byte_size'] = 5
            elif fault == 'function': self.recipe['functions'][0]['coff_symbol'] = '_missing'
            elif fault == 'abi': self.recipe['functions'][0]['abi'] = 'register'
            elif fault == 'extra': self.recipe['functions'].append(dict(self.recipe['functions'][0]))
            else: self.recipe['data'] = []
            self.write_recipe()
            with self.subTest(fault=fault), self.assertRaises(ValueError): self.read()

    def test_every_original_instruction_operand_and_initializer_byte_is_checked(self):
        old = self.native_code
        for i in range(len(old)):
            damaged = bytearray(old); damaged[i] ^= 1; self.native_code = bytes(damaged)
            with self.subTest(offset=i), self.assertRaises(ValueError): self.read()
        self.native_code = old; self.native_data = bytes(4)
        with self.assertRaisesRegex(ValueError, 'initializer'): self.read()

    def test_initializer_cannot_move_or_hide_extra_storage(self):
        for fault in ('value', 'address', 'source_file', 'unowned'):
            recipe = deepcopy(self.recipe)
            if fault == 'value': self.recipe['data'][0]['uint32'] = [2]
            elif fault == 'address': self.recipe['data'][0]['va'] += 4
            elif fault == 'source_file': self.recipe['source_file'] = 'other.c'
            else: self.recipe['data'] = []
            self.write_recipe()
            with self.subTest(fault=fault), self.assertRaises(ValueError): self.read()
            self.recipe = recipe


    def test_paths_foreign_archives_and_unregistered_recipe_shapes_rejected(self):
        for source in ('decomp/src/fake.json', '../outside.json', 'docs/library/../fake.json'):
            with self.subTest(source=source), self.assertRaises(ValueError): vendor.read_recipe(self.root, source)
        self.recipe['library'] = '../LIBC.LIB'; self.write_recipe()
        with self.assertRaises(ValueError): self.read()


def assembly_bytes():
    """Synthetic complete MASM-like object; no executable target bytes."""
    code = b'\x90\xc2\x10\x00'
    def symbol(name, section, kind, storage, aux=0):
        return name.encode().ljust(8, b'\0') + struct.pack('<IhHBB', 0, section, kind, storage, aux)
    def section(name, size, offset, flags):
        return name.ljust(8, b'\0') + struct.pack('<IIIIIIHHI', 0, 0, size, offset, 0, 0, 0, 0, flags)
    table = symbol('.file', -2, 0, 103, 1) + b'intel\\llmul.asm'.ljust(18, b'\0')
    table += symbol('.text', 1, 0, 3, 1) + struct.pack('<I', len(code)) + bytes(14)
    table += symbol('.data', 2, 0, 3, 1) + bytes(18) + symbol('__allmul', 1, 32, 2)
    return (struct.pack('<HHIIIHH', 0x14c, 2, 0, 104, 7, 0, 0) +
            section(b'.text', 4, 100, 0x60500020) + section(b'.data', 0, 0, 0xc0500040) +
            code + table + struct.pack('<I', 4))


class AssemblyMetadataTests(unittest.TestCase):
    def setUp(self):
        self.member = assembly_bytes()
        self.recipe = dict(functions=[dict(coff_symbol='__allmul')], data=[],
                           source_file='intel\\llmul.asm', abi_check=vendor.ABI_CHECK)

    def test_only_flags_selection_and_whole_symbol_record_order_change(self):
        from matching_core import Coff
        derived = vendor.order_assembly(self.member, self.recipe)
        before, after = Coff(self.member), Coff(derived)
        with self.assertRaises(ValueError): before.function('__allmul')
        self.assertEqual(after.function('__allmul'), (self.member[100:104], []))
        self.assertEqual(derived[100:104], self.member[100:104])
        expected = bytearray(self.member)
        struct.pack_into('<I', expected, 56, 0x60501020)
        expected[104+3*18+14] = 1
        table = bytes(expected[104:104+7*18])
        expected[104:104+7*18] = table[:72] + table[108:126] + table[72:108]
        self.assertEqual(derived, bytes(expected))
        self.assertEqual({s['name']:s for s in before.symbols.values() if s['name']!='.text'},
                         {s['name']:s for s in after.symbols.values() if s['name']!='.text'})

    def test_unknown_entries_partial_sections_data_and_index_references_rejected(self):
        for fault in ('entry', 'extra_function', 'data_recipe', 'scope', 'check', 'public_offset',
                      'line_numbers', 'selection', 'extra_storage', 'code_flags', 'data_flags', 'section_extent'):
            raw, recipe = bytearray(self.member), deepcopy(self.recipe)
            if fault=='entry': recipe['functions'][0]['coff_symbol']='__other'
            elif fault=='extra_function': recipe['functions'] *= 2
            elif fault=='data_recipe': recipe['data']=[{}]
            elif fault=='scope': recipe['source_file']='fixture.c'
            elif fault=='check': recipe['abi_check']='decomp/src/fake.c'
            elif fault=='public_offset': struct.pack_into('<I',raw,104+6*18+8,1)
            elif fault=='line_numbers': struct.pack_into('<H',raw,54,1)
            elif fault=='selection': raw[104+3*18+14]=1
            elif fault=='extra_storage': struct.pack_into('<I',raw,76,4)
            elif fault=='code_flags': struct.pack_into('<I',raw,56,0x60501020)
            elif fault=='data_flags': struct.pack_into('<I',raw,96,0xc0500080)
            else: struct.pack_into('<I',raw,104+3*18,3)
            with self.subTest(fault=fault), self.assertRaises(ValueError): vendor.order_assembly(bytes(raw), recipe)


class AssemblyArchiveTests(unittest.TestCase):
    write_recipe = VendorObjectTests.write_recipe
    write_archive = VendorObjectTests.write_archive
    read = VendorObjectTests.read
    def setUp(self):
        VendorObjectTests.setUp(self)
        self.member = assembly_bytes()
        self.native_code = self.member[100:104]
        self.recipe.update(schema_version=2, source_file='intel\\llmul.asm',
            member_sha256=sha(self.member), abi_check=vendor.ABI_CHECK,
            functions=[dict(symbol='_allmul',coff_symbol='__allmul',rva=0x1080,byte_size=4,
                            abi='compiler-private four-DWORD operands; RET16')], data=[])
        self.write_archive(archive(self.member))

    def abi_proof(self):
        from matching_build import windows_path
        source=self.root/vendor.ABI_CHECK;source.parent.mkdir(parents=True);source.write_text('typedef char Word4[sizeof(int)==4?1:-1];\n')
        (self.root/'decomp/matching.json').write_text(json.dumps(dict(flags=[])))
        obj=self.root/'build/matching/current/abi.obj';obj.write_bytes(struct.pack('<HHIIIHHI',0x14c,0,0,20,0,0,0,4))
        log=self.root/'build/matching/current/abi.log';log.write_bytes(b'fixture successful compilation')
        command=[str(self.compiler/'bin/CL.EXE'),'/I'+windows_path(self.root/'decomp/include'),'/Fo'+windows_path(obj),windows_path(source)]
        if vendor.os.name!='nt':command.insert(0,'wine')
        return dict(source=vendor.ABI_CHECK,source_sha256=sha(source.read_bytes()),
            toolchain_lock=sha((self.root/'decomp/toolchain.lock.json').read_bytes()),command=command,
            object=obj.relative_to(self.root).as_posix(),sha256=sha(obj.read_bytes()),
            log=log.relative_to(self.root).as_posix(),log_sha256=sha(log.read_bytes()))

    def test_compiler_abi_object_is_required_and_cannot_add_code_or_use_stale_evidence(self):
        proof=self.abi_proof();vendor.validate_abi_check(self.root,proof)
        for field in ('source_sha256','toolchain_lock','sha256','log_sha256'):
            damaged=dict(proof);damaged[field]='0'*64
            with self.subTest(field=field),self.assertRaises(ValueError):vendor.validate_abi_check(self.root,damaged)
        damaged=deepcopy(proof);damaged['command'].append('/O2')
        with self.assertRaises(ValueError):vendor.validate_abi_check(self.root,damaged)
        # Even a freshly hash-bound object cannot supply storage/instructions.
        (self.root/proof['object']).write_bytes(self.member);proof['sha256']=sha(self.member)
        with self.assertRaisesRegex(ValueError,'code-free'):vendor.validate_abi_check(self.root,proof)

    def test_memmove_schema_cannot_promote_an_unrelated_member(self):
        self.recipe.update(schema_version=3)
        self.recipe['functions'][0].update(coff_symbol='_memmove',rva=0x71df0,byte_size=334)
        self.write_recipe()
        with self.assertRaisesRegex(ValueError,'complete standalone memmove'):
            self.read()

    def test_assembly_archive_requires_original_equality_and_explicit_compiler_abi_proof(self):
        recipe, derived, proof, symbols = self.read()
        self.assertNotEqual(derived,self.member)
        self.assertEqual(proof['member_sha256'],sha(self.member))
        self.assertEqual(proof['metadata_conversion']['derived_object_sha256'],sha(derived))
        self.assertEqual(symbols,{'__allmul':0x401080})
        for offset in range(len(self.native_code)):
            old=self.native_code; changed=bytearray(old);changed[offset]^=1;self.native_code=bytes(changed)
            with self.subTest(offset=offset),self.assertRaises(ValueError):self.read()
            self.native_code=old


if __name__ == '__main__': unittest.main()
