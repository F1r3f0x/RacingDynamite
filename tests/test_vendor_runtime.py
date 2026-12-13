"""Vendor defaults cannot change game payloads, hide globals or escape pinned inputs."""
import hashlib
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
from types import SimpleNamespace as NS
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from matching_core import Coff, sha
from vendor_runtime import ALIASES, default_libraries, game_map, rename_imports, verify_misc_reserved, game_recipe
from vendor_runtime import check_game_initializers
from vendor_runtime import align_keyboard_thunk_group
from vendor_runtime import link_vendor
import build_link_host
import link_production


def object_bytes(alias='_Crt_Random', defined=False, directives='-defaultlib:LIBC -defaultlib:OLDNAMES ',
                 export='_test', code=b'\xe8\0\0\0\0\xc3', site=1, kind=20, flags=0x60501020):
    directive = directives.encode('ascii')
    data_start = 100
    relocation = data_start + len(code) + len(directive)
    symbols = relocation + 10
    strings = bytearray(b'\0' * 4)
    def name(value):
        data = value.encode('ascii')
        if len(data) <= 8:
            return data.ljust(8, b'\0')
        offset = len(strings)
        strings.extend(data + b'\0')
        return struct.pack('<II', 0, offset)
    table = name(export) + struct.pack('<IhHBB', 0, 1, 32, 2, 0)
    table += name(alias) + struct.pack('<IhHBB', 0, int(defined), 32, 2, 0)
    struct.pack_into('<I', strings, 0, len(strings))
    section = lambda n, size, at, refs, count, flags: n.ljust(8, b'\0') + struct.pack('<IIIIIIHHI', 0, 0, size, at, refs, 0, count, 0, flags)
    return (struct.pack('<HHIIIHH', 0x14c, 2, 0, symbols, 2, 0, 0) +
            section(b'.text', len(code), data_start, relocation, 1, flags) +
            section(b'.drectve', len(directive), data_start + len(code), 0, 0, 0x100a00) +
            code + directive + struct.pack('<IIH', site, 1, kind) + table + strings)


class RuntimeAliasTests(unittest.TestCase):
    def test_only_undefined_names_and_relocation_targets_change(self):
        for old_name, canonical in ALIASES.items():
            raw = object_bytes(old_name)
            output, changed = rename_imports(raw)
            before, after = Coff(raw), Coff(output)
            self.assertEqual(changed, {old_name: canonical})
            self.assertEqual(before.function('_test')[0], after.function('_test')[0])
            self.assertEqual(after.function('_test')[1], [(1, canonical, 20)])
            self.assertEqual([(s['data'], s['size'], s['flags']) for s in before.sections],
                             [(s['data'], s['size'], s['flags']) for s in after.sections])

    def test_defined_runtime_symbol_is_not_rebound(self):
        with self.assertRaisesRegex(ValueError, 'undefined external'):
            rename_imports(object_bytes(defined=True))

    def test_foreign_trailing_metadata_is_not_removed(self):
        with self.assertRaisesRegex(ValueError, 'trailing metadata'):
            rename_imports(object_bytes() + b'unowned trailer')
        raw = object_bytes('_unrelated') + b'unowned trailer'
        self.assertEqual(rename_imports(raw), (raw, {}))

    def test_nonexternal_symbol_is_not_rebound(self):
        raw = bytearray(object_bytes())
        start = struct.unpack_from('<I', raw, 8)[0]
        raw[start + 18 + 16] = 3
        with self.assertRaisesRegex(ValueError, 'undefined external'):
            rename_imports(bytes(raw))

    def test_checkpoint_binds_only_the_authenticated_retired_subset(self):
        aliases = {'_Crt_Random': '_rand', '_Crt_SeedRandom': '_srand'}
        raw = object_bytes('_Crt_New')
        self.assertEqual(rename_imports(raw, aliases=aliases), (raw, {}))
        converted, changes = rename_imports(object_bytes(), aliases=aliases)
        self.assertEqual(changes, {'_Crt_Random': '_rand'})
        self.assertEqual(Coff(converted).function('_test')[1], [(1, '_rand', 20)])
        with self.assertRaisesRegex(ValueError, 'authenticated canonical'):
            rename_imports(raw, aliases={'_Crt_New': '_malloc'})


class DefaultLibraryTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        (self.root / 'decomp').mkdir()
        self.compiler = self.root / 'compiler'
        (self.compiler / 'lib').mkdir(parents=True)
        self.files = {}
        for name in ('LIBC.LIB', 'OLDNAMES.LIB'):
            data = ('pinned ' + name).encode('ascii')
            (self.compiler / 'lib' / name).write_bytes(data)
            self.files['lib/' + name] = sha(data)
        self.obj = self.root / 'game.obj'
        self.obj.write_bytes(object_bytes())
        self.write_lock()

    def write_lock(self):
        (self.root / 'decomp/toolchain.lock.json').write_text(json.dumps(dict(files=self.files)))

    def check(self):
        return default_libraries([self.obj], self.compiler, self.root)

    def test_original_defaults_are_hash_bound(self):
        result = self.check()
        self.assertEqual([r['name'] for r in result], ['LIBC.LIB', 'OLDNAMES.LIB'])
        self.assertTrue(all(sha(Path(r['path']).read_bytes()) == r['sha256'] for r in result))

    def test_case_and_quoted_basename(self):
        self.obj.write_bytes(object_bytes(directives=' /DEFAULTLIB:"libc.lib" -defaultlib:oldnames '))
        self.assertEqual(len(self.check()), 2)

    def test_modified_vendor_archive_rejected(self):
        (self.compiler / 'lib/LIBC.LIB').write_bytes(b'changed')
        with self.assertRaisesRegex(ValueError, 'differs'):
            self.check()

    def test_unpinned_or_path_directives_rejected(self):
        for directive in ('-defaultlib:foreign', '-defaultlib:../LIBC.LIB', '-defaultlib:"C:\\LIBC.LIB"'):
            self.obj.write_bytes(object_bytes(directives=directive))
            with self.subTest(directive=directive), self.assertRaises(ValueError):
                self.check()

    def test_disabling_directive_rejected(self):
        self.obj.write_bytes(object_bytes(directives='-defaultlib:LIBC /NODEFAULTLIB'))
        with self.assertRaisesRegex(ValueError, 'disables'):
            self.check()

    def test_missing_directive_and_ambiguous_lock_rejected(self):
        self.obj.write_bytes(object_bytes(directives=''))
        with self.assertRaisesRegex(ValueError, 'No compiler'):
            self.check()
        self.obj.write_bytes(object_bytes())
        self.files['lib/libc.lib'] = self.files['lib/LIBC.LIB']
        self.write_lock()
        with self.assertRaisesRegex(ValueError, 'Ambiguous'):
            self.check()


class VendorMapTests(unittest.TestCase):
    def line(self, name, address, owner):
        return f' 0001:00000000 {name} {address:08x} f {owner}'

    def test_vendor_file_statics_do_not_enter_game_namespace(self):
        text = '\n'.join([self.line('_game', 0x401000, 'game.obj'),
                          self.line('_rand', 0x402000, 'LIBC:rand.obj'), 'Static symbols',
                          self.line('_wcsncnt', 0x403000, 'LIBC:aw_cmp.obj'),
                          self.line('_wcsncnt', 0x404000, 'LIBC:wcstombs.obj')])
        result = game_map(text)
        self.assertEqual(set(result), {'_game', '_rand'})

    def test_duplicate_vendor_globals_still_fail(self):
        text = self.line('_rand', 0x401000, 'LIBC:a.obj') + '\n' + self.line('_rand', 0x402000, 'LIBC:b.obj')
        with self.assertRaisesRegex(ValueError, 'Ambiguous'):
            game_map(text)

    def test_duplicate_game_statics_still_fail(self):
        text = 'Static symbols\n' + self.line('_private', 0x401000, 'alpha.obj') + '\n' + self.line('_private', 0x402000, 'beta.obj')
        with self.assertRaisesRegex(ValueError, 'Ambiguous'):
            game_map(text)

    def test_unknown_vendor_static_owner_is_not_filtered(self):
        text = 'Static symbols\n' + self.line('_private', 0x401000, 'FOREIGN:a.obj') + '\n' + self.line('_private', 0x402000, 'FOREIGN:b.obj')
        with self.assertRaisesRegex(ValueError, 'Ambiguous'):
            game_map(text)


class KeyboardAlignmentTests(unittest.TestCase):
    def member(self, **changes):
        values = dict(alias='__imp__GlobalFree@4', export='_GlobalFree@4', code=b'\xff\x25'+bytes(4),
                      site=2, kind=6, flags=0x60201020)
        values.update(changes)
        payload = object_bytes(**values)
        header = b'KERNEL32.dll13/'.ljust(16) + b' '*32 + str(len(payload)).encode().ljust(10) + b'`\n'
        return header + payload + b'\n'*(len(payload) % 2)

    def test_only_thunk_group_alignment_metadata_changes(self):
        raw = b'!<arch>\n' + self.member()
        output, proof = align_keyboard_thunk_group(raw)
        field = proof['changes'][0]['file_offset']
        self.assertEqual(raw[:field], output[:field])
        self.assertEqual(raw[field+4:], output[field+4:])
        self.assertEqual(struct.unpack_from('<I', output, field)[0], 0x60401020)
        self.assertFalse(proof['instruction_bytes_changed'])
        self.assertFalse(proof['relocation_records_changed'])

    def test_changed_sdk_code_references_or_flags_are_rejected(self):
        for fault in [dict(code=b'\xe8'+bytes(4)+b'\xc3'), dict(alias='_replacement'),
                      dict(kind=20), dict(site=1), dict(flags=0x60401020)]:
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                align_keyboard_thunk_group(b'!<arch>\n' + self.member(**fault))

    def test_missing_and_duplicate_group_owners_are_rejected(self):
        for members in [self.member(export='_other'), self.member()+self.member()]:
            with self.assertRaisesRegex(ValueError, 'exactly one'):
                align_keyboard_thunk_group(b'!<arch>\n' + members)


class GameProjectionTests(unittest.TestCase):
    def test_complete_game_order_has_no_retired_or_foreign_source_rows(self):
        sources = {'decomp/src/game.c'}
        rows = [dict(source='decomp/src/game.c', symbol='_first', rva=0x1000, byte_size=1),
                dict(source='decomp/src/crt_heap.c', symbol='_malloc', rva=0x2000, byte_size=1),
                dict(source='decomp/src/game.c', symbol='_last', rva=0x3000, byte_size=1)]
        recipe = dict(schema_version=1, target_sha256='0' * 64, evidence='evidence', regions=rows)
        functions = [dict(source=r['source'], symbol=r['symbol']) for r in (rows[0], rows[2])]
        with self.assertRaisesRegex(ValueError, 'foreign source'):
            game_recipe(recipe, sources, functions)
        recipe['regions'] = [rows[0], rows[2]]
        self.assertEqual(game_recipe(recipe, sources, functions)['regions'], recipe['regions'])
        with self.assertRaisesRegex(ValueError, 'omitted or added'):
            game_recipe(recipe, sources, functions[:-1])


class LinuxLinkHostTests(unittest.TestCase):
    def test_modified_heap_policy_is_rejected_before_fetch_or_build(self):
        with tempfile.TemporaryDirectory() as scratch:
            work = Path(scratch)
            drive, heap = work / 'drive.patch', work / 'heap.patch'
            drive.write_bytes(b'qualified drive mapping')
            heap.write_bytes(b'modified heap policy')
            recipe = dict(drive_patch_sha256=sha(drive.read_bytes()),
                          heap_patch_sha256=sha(b'qualified heap policy'))
            with patch.object(build_link_host.platform, 'system', return_value='Linux'), \
                    patch.object(build_link_host.platform, 'machine', return_value='x86_64'), \
                    patch.object(build_link_host.subprocess, 'run') as run:
                with self.assertRaisesRegex(ValueError, 'deterministic-heap source differs'):
                    build_link_host.build(work / 'source', work / 'build', drive,
                                          heap, recipe, 1)
                run.assert_not_called()

    def test_requires_exact_host_in_compiler_sibling_runtime(self):
        with tempfile.TemporaryDirectory() as scratch:
            root = Path(scratch)
            compiler = root / 'toolchain/msvc420'
            host = root / 'runtime/ignition-link-host/wibo'
            recipe = dict(executable_sha256=sha(b'qualified'))
            (root / 'decomp').mkdir()
            (root / 'decomp/toolchain.lock.json').write_text(json.dumps(dict(linux_link_host=recipe)))
            host.parent.mkdir(parents=True)
            for data in (None, b'different'):
                if data is not None:
                    host.write_bytes(data)
                with self.subTest(data=data), self.assertRaisesRegex(ValueError, 'Missing or modified'):
                    build_link_host.verified_host(root, compiler)
            host.write_bytes(b'qualified')
            self.assertEqual(build_link_host.verified_host(root, compiler), (host, recipe))


class DebugMiscTests(unittest.TestCase):
    def fixture(self):
        raw = bytearray(b'C' * 128 + struct.pack('<II', 1, 272) + b'\0XYZ' + bytes(260))
        image = NS(sections=[NS(PointerToRawData=64, SizeOfRawData=64)],
            DIRECTORY_ENTRY_DEBUG=[NS(struct=NS(Type=4, PointerToRawData=128, SizeOfData=272))])
        return raw, image

    def test_linker_must_emit_reserved_zero_bytes(self):
        raw, image = self.fixture()
        with patch('vendor_runtime.pefile.PE', return_value=image):
            with self.assertRaisesRegex(ValueError, r'nonzero IMAGE_DEBUG_MISC'):
                verify_misc_reserved(bytes(raw))
            raw[137:140] = bytes(3)
            proof = verify_misc_reserved(bytes(raw))
            self.assertEqual(proof['file_offset'], 137)
            self.assertEqual(proof['value'], '000000')
            self.assertEqual(proof['linker_output_sha256'], hashlib.sha256(raw).hexdigest())

    def test_overlay_cannot_point_at_runtime_code(self):
        raw, image = self.fixture()
        image.DIRECTORY_ENTRY_DEBUG[0].struct.PointerToRawData = 64
        with patch('vendor_runtime.pefile.PE', return_value=image), self.assertRaisesRegex(ValueError, 'outside'):
            verify_misc_reserved(bytes(raw))

    def test_payload_fields_are_not_silently_repaired(self):
        for offset, value in [(128, 2), (132, 1), (136, 1)]:
            raw, image = self.fixture()
            raw[offset] = value
            with self.subTest(offset=offset), patch('vendor_runtime.pefile.PE', return_value=image), self.assertRaisesRegex(ValueError, 'fields'):
                verify_misc_reserved(bytes(raw))

    def test_duplicate_or_overlapping_debug_payloads_rejected(self):
        for kind in [4, 2]:
            raw, image = self.fixture()
            image.DIRECTORY_ENTRY_DEBUG.append(NS(struct=NS(Type=kind, PointerToRawData=128, SizeOfData=272)))
            with self.subTest(kind=kind), patch('vendor_runtime.pefile.PE', return_value=image), self.assertRaises(ValueError):
                verify_misc_reserved(bytes(raw))


class GameInitializerTests(unittest.TestCase):
    def fixture(self):
        raw = bytearray(180)
        for i, name in enumerate((b'.drectve', b'.debug$S', b'.CRT$XCU', b'.debug$T')):
            raw[20 + 40*i:28 + 40*i] = name
        slot = dict(data=bytes(4), size=4, flags=0xc0300040,
                    relocations=[(0, '_Menu_InitModelDataThunk', 6)])
        coff = NS(sections=[{}, {}, slot, {}], symbols={
            0: dict(name='_g_startupMenuInitializer', section=3, value=0, storage=2),
            1: dict(name='_Menu_InitModelDataThunk', section=0, value=0, storage=2)})
        return raw, coff

    def test_game_callback_is_required_after_retiring_crt_owner(self):
        raw, coff = self.fixture()
        with patch('vendor_runtime.Coff', return_value=coff):
            check_game_initializers(bytes(raw))
            coff.sections[2]['relocations'] = []
            with self.assertRaises(ValueError):
                check_game_initializers(bytes(raw))

    def test_metadata_cannot_supply_code_or_another_callback(self):
        for change in ('code', 'callback', 'payload', 'public'):
            raw, coff = self.fixture()
            if change == 'code':
                raw[100:108] = b'.text\0\0\0'
            elif change == 'callback':
                coff.sections[2]['relocations'] = [(0, '_replacement', 6)]
            elif change == 'payload':
                coff.sections[2]['data'] = b'\1\0\0\0'
            else:
                coff.symbols[2] = dict(name='_extra', section=3, value=0, storage=2)
            with self.subTest(change=change), patch('vendor_runtime.Coff', return_value=coff), self.assertRaises(ValueError):
                check_game_initializers(bytes(raw))


class RuntimeModeTests(unittest.TestCase):
    def test_unbound_prepared_arguments_fail_before_support_compilation(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            path = directory / 'inputs.json'
            (directory / 'arguments.json').write_text('["/NOLOGO"]')
            (directory / 'link.rsp').write_bytes(b'"/NOLOGO"\n')
            path.write_text(json.dumps(dict(state='prepared_vendor_link', inputs={}, artifact_hashes={})))
            with patch('vendor_runtime.toolchain', return_value=directory), \
                    patch('vendor_runtime.input_hashes', return_value={}), \
                    patch('vendor_runtime.build_game_metadata') as metadata, \
                    patch('vendor_runtime.subprocess.run') as run:
                with self.assertRaisesRegex(ValueError, 'argument binding'):
                    link_vendor(path, directory)
                metadata.assert_not_called()
                run.assert_not_called()

    def test_default_runtime_links_directly_from_prepared_source_inputs(self):
        prepared, result = Path('inputs.json'), Path('vendor.json')
        with patch('link_production.prepare', return_value=prepared) as prepare, patch('vendor_runtime.link_vendor', return_value=result) as link:
            self.assertEqual(link_production.link(1, 2, 3), result)
            prepare.assert_called_once()
            link.assert_called_once_with(prepared, link_production.ROOT)
        self.assertFalse(hasattr(link_production, 'link_reconstructed'))

    def test_failed_preparation_never_links(self):
        with patch('link_production.prepare', side_effect=ValueError('stale sources')), patch('vendor_runtime.link_vendor') as link:
            with self.assertRaisesRegex(ValueError, 'stale sources'):
                link_production.link(1, 2, 3)
            link.assert_not_called()

    def test_removed_reconstruction_mode_cannot_be_requested(self):
        with patch('link_production.prepare') as prepare, self.assertRaises(TypeError):
            link_production.link(1, 2, 3, runtime='reconstructed')
        prepare.assert_not_called()


    def test_removed_manual_crt_support_cannot_be_requested(self):
        for option in ('seh', 'crt_fp_numeric'):
            with self.subTest(option=option), patch('link_production.prepare') as prepare:
                with self.assertRaises(TypeError):
                    link_production.link(1, 2, 3, **{option: 'retired.json'})
                prepare.assert_not_called()


if __name__ == '__main__':
    unittest.main()
