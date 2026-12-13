"""Named DLL lookup and metadata-only stdcall binding invariants."""
import copy
import json
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from build_directinput_imports import RENAMES, decorate_object, resolve_binding
from matching_core import Coff
from windows_tracking import ROOT, load_target, pe_inventory


def metadata_object(names=None):
    # Data-only COFF fixture: no executable instruction bytes or function bodies.
    names = names or list(RENAMES)
    payload = b'DirectInputCreateA\0'
    strings = bytearray(b'\0' * 4)
    symbols = bytearray()
    for name in names:
        offset = len(strings)
        strings.extend(name.encode() + b'\0')
        symbols.extend(struct.pack('<IIIhHBB', 0, offset, 0, 1, 0, 2, 0))
    struct.pack_into('<I', strings, 0, len(strings))
    header = struct.pack('<HHIIIHH', 0x14c, 1, 0, 60 + len(payload), len(names), 0, 0)
    section = struct.pack('<8sIIIIIIHHI', b'.rdata', 0, 0, len(payload), 60, 0, 0, 0, 0, 0x40000040)
    return header + section + payload + symbols + strings


class DirectInputImportTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.recipe = json.loads((ROOT / 'decomp/imports.json').read_text())
        cls.definitions = json.loads((ROOT / 'decomp/matching.json').read_text())['global_symbols']

    def test_named_lookup_and_both_original_callers(self):
        b = resolve_binding(self.recipe, self.definitions, self.original)
        self.assertEqual((b['dll'], b['name'], b['argument_bytes']), ('DINPUT.dll', 'DirectInputCreateA', 16))
        self.assertEqual(b['call_rvas'], [0x55b1a, 0x55cba])
        self.assertEqual(b['iat_va'], 0x64c2a4)

    def test_wrong_dll_rejected(self):
        recipe = copy.deepcopy(self.recipe)
        next(d for d in recipe['descriptors'] if d['dll'].upper() == 'DINPUT.DLL')['dll'] = 'DINPUT8.dll'
        with self.assertRaisesRegex(ValueError, 'single DINPUT'):
            resolve_binding(recipe, self.definitions, self.original)

    def test_decorated_dll_lookup_is_not_an_abi_fix(self):
        recipe = copy.deepcopy(self.recipe)
        next(d for d in recipe['descriptors'] if d['dll'].upper() == 'DINPUT.DLL')['imports'][0]['name'] += '@16'
        with self.assertRaisesRegex(ValueError, 'named lookup'):
            resolve_binding(recipe, self.definitions, self.original)

    def test_wrong_original_thunk_rejected(self):
        definitions = copy.deepcopy(self.definitions)
        definitions['_DirectInputCreateA@16']['va'] += 6
        with self.assertRaises(ValueError):
            resolve_binding(self.recipe, definitions, self.original)

    def test_original_timed_caller_required(self):
        raw = bytearray(self.original)
        _, sections = pe_inventory(raw)
        section = next(s for s in sections if s['rva'] <= 0x55cba < s['rva'] + s['raw_size'])
        raw[section['raw_offset'] + 0x55cba - section['rva']] = 0x90
        with self.assertRaisesRegex(ValueError, 'caller'):
            resolve_binding(self.recipe, self.definitions, raw)

    def test_only_symbol_names_change_and_data_is_unchanged(self):
        raw = metadata_object()
        before, after = Coff(raw), Coff(decorate_object(raw))
        self.assertEqual(before.sections, after.sections)
        self.assertEqual({s['name'] for s in after.symbols.values()}, set(RENAMES.values()))
        self.assertEqual(after.sections[0]['data'], b'DirectInputCreateA\0')

    def test_missing_source_label_rejected(self):
        with self.assertRaisesRegex(ValueError, 'source labels'):
            decorate_object(metadata_object(['_DirectInputCreateA', 'other']))

    def test_existing_decorated_label_collision_rejected(self):
        with self.assertRaisesRegex(ValueError, 'colliding'):
            decorate_object(metadata_object(list(RENAMES) + ['_DirectInputCreateA@16']))

    def test_trailing_string_table_data_rejected(self):
        with self.assertRaisesRegex(ValueError, 'after COFF string table'):
            decorate_object(metadata_object() + b'unexpected')

    def test_undefined_label_cannot_replace_an_import_definition(self):
        raw = bytearray(metadata_object())
        symbol_offset = struct.unpack_from('<I', raw, 8)[0]
        struct.pack_into('<h', raw, symbol_offset + 12, 0)
        with self.assertRaisesRegex(ValueError, 'defined import'):
            decorate_object(raw)

class DirectInputArchiveIdentityTests(unittest.TestCase):
    @staticmethod
    def archive(count=4):
        # Arbitrary metadata-only bodies, not COFF code, test fixed-offset preservation.
        result = bytearray(b'!<arch>\n')
        for name, data in [(b'/', b'index'), (b'//', b'longname')] + [(b'/0', bytes([i]) * (i + 2)) for i in range(count)]:
            header = name.ljust(16, b' ') + b'0'.ljust(12, b' ') + b'0'.ljust(6, b' ') * 2 + b'0'.ljust(8, b' ') + str(len(data)).encode().ljust(10, b' ') + b'`\n'
            result.extend(header + data + (b'\n' if len(data) & 1 else b''))
        return bytes(result)

    def test_member_names_rebound_without_changing_payloads(self):
        from build_directinput_imports import archive_member_names, bind_archive_identity
        from build_directplay_imports import archive_members
        raw = self.archive()
        result = bind_archive_identity(raw)
        self.assertEqual(len(raw), len(result))
        self.assertEqual(list(archive_members(raw)), list(archive_members(result)))
        self.assertEqual(archive_member_names(result), [b'DINPUT.dll/'] * 4)
        self.assertEqual(bind_archive_identity(result), result)

    def test_wrong_member_count_rejected(self):
        from build_directinput_imports import bind_archive_identity
        with self.assertRaisesRegex(ValueError, 'four'):
            bind_archive_identity(self.archive(3))

    def test_path_member_identity_rejected_before_link(self):
        from build_directinput_imports import validate_library
        with self.assertRaisesRegex(ValueError, 'Bare DLL archive member identity'):
            validate_library(self.archive(), {})


if __name__ == '__main__':
    unittest.main()
