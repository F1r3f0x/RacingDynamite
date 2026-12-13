"""The ordinary source symbols must retain one writable, numeric data span."""
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from matching_core import Coff, sha
import scene_flare_storage as scene
from workflow import check_scene_storage


def scene_object(flags=0xc0000040, moved=False, duplicate=False, wrong=False, reloc=False):
    data = bytearray(scene.render())
    if wrong:
        data[48:52] = bytes(4)
    names = bytearray(bytes(4))
    symbols = list(scene.FIELDS.items())
    if duplicate:
        symbols.append(symbols[0])
    table = bytearray()
    for name, (value, _) in symbols:
        offset = len(names)
        names += name.encode() + b'\0'
        if moved and name == '_g_racePathIntervals498480':
            value += 4
        table += struct.pack('<IIIhHBB', 0, offset, value, 1, 0, 2, 0)
    struct.pack_into('<I', names, 0, len(names))
    refs = struct.pack('<IIH', 48, 0, 6) if reloc else b''
    header = struct.pack('<HHIIIHH', 0x14c, 1, 0, 60 + len(data) + len(refs), len(symbols), 0, 0)
    section = b'.data\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, len(data), 60,
                  60 + len(data) if refs else 0, 0, int(reloc), 0, flags)
    return bytes(header + section + data + refs + table + names)


class SceneStorageTests(unittest.TestCase):
    def test_all_numeric_words_and_canonical_offsets(self):
        self.assertEqual(scene.compiled_span(Coff(scene_object())), scene.render())
        self.assertEqual(len(scene.render()), 84)
        self.assertEqual(struct.unpack_from('<2i', scene.render(), 48), (6553500, 6553500))

    def test_readonly_code_and_bss_flags_rejected(self):
        for flags in (0x40000040, 0xe0000040, 0xc0000060, 0xc00000c0):
            with self.subTest(flags=flags), self.assertRaises(ValueError):
                scene.compiled_span(Coff(scene_object(flags=flags)))

    def test_moved_field_cannot_be_repaired_by_a_global_address_map(self):
        with self.assertRaisesRegex(ValueError, 'adjacency'):
            scene.compiled_span(Coff(scene_object(moved=True)))

    def test_old_zero_projection_initializer_rejected(self):
        with self.assertRaisesRegex(ValueError, 'initializer'):
            scene.compiled_span(Coff(scene_object(wrong=True)))

    def test_pointer_initializer_rejected(self):
        with self.assertRaisesRegex(ValueError, 'pointer relocations'):
            scene.compiled_span(Coff(scene_object(reloc=True)))

    def test_duplicate_or_missing_definition_rejected(self):
        with self.assertRaisesRegex(ValueError, 'ambiguous'):
            scene.compiled_span(Coff(scene_object(duplicate=True)))
        coff = Coff(scene_object())
        del coff.symbols[next(i for i, s in coff.symbols.items() if s['name'] == '_g_sceneFlareMeshPrefix')]
        with self.assertRaisesRegex(ValueError, 'Missing'):
            scene.compiled_span(coff)

    def test_gate_requires_a_bound_manifest_and_records_compiled_result(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            header = root / scene.HEADER
            header.parent.mkdir(parents=True)
            header.write_text('/* adopted storage views */\n')
            with self.assertRaisesRegex(ValueError, 'one complete build manifest'):
                check_scene_storage(root, {'artifacts': {}})
            path = root / 'build/matching/current/build.json'
            path.parent.mkdir(parents=True)
            path.write_text('{}')
            report = {'artifacts': {path.relative_to(root).as_posix(): sha(path.read_bytes())}}
            with patch('scene_flare_storage.validate', return_value={'initialized_bytes': 84}) as validate:
                check_scene_storage(root, report)
                validate.assert_called_once_with(root, manifest_path=path)
                self.assertEqual(report['scene_storage']['initialized_bytes'], 84)
            path.write_text('{"changed": true}')
            with self.assertRaisesRegex(ValueError, 'manifest differs'):
                check_scene_storage(root, report)


if __name__ == '__main__':
    unittest.main()
