"""Production linking must not admit partial, stale or altered code input sets."""
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest
from unittest.mock import patch
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from link_production import prepared_arguments, response_bytes, validate_build
from matching_core import sha


def metadata_object():
    name = b'__except_list\0'
    return (struct.pack('<HHIIIHH', 0x14c, 0, 0, 20, 1, 0, 0) +
            struct.pack('<IIIhHBB', 0, 4, 0, -1, 0, 2, 0) +
            struct.pack('<I', 4 + len(name)) + name)


def code_object():
    return (struct.pack('<HHIIIHH', 0x14c, 1, 0, 61, 1, 0, 0) +
            b'.text\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, 1, 60, 0, 0, 0, 0, 0x60501020) +
            b'\xc3' + b'_test\0\0\0' + struct.pack('<IhHBB', 0, 1, 0x20, 2, 0) + struct.pack('<I', 4))


class ProductionLinkTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        directory = self.root / 'build/matching/fixture'
        directory.mkdir(parents=True)
        (self.root / 'decomp').mkdir()
        (self.root / 'decomp/toolchain.lock.json').write_bytes(b'{}')
        self.obj = directory / 'alpha.obj'
        self.obj.write_bytes(code_object())
        self.path = directory / 'build.json'
        self.data = dict(inputs={}, toolchain_lock=sha(b'{}'), objects={
            'decomp/src/alpha.c': dict(exit_code=0, sha256=sha(self.obj.read_bytes()),
                                       object='build/matching/fixture/alpha.obj')})
        self.functions = [dict(source_path='decomp/src/alpha.c', analysis_stage='reconstructed')]
        self.patches = [patch('link_production.input_hashes', return_value={}),
                        patch('link_production.inventory', side_effect=lambda root: self.functions)]
        for p in self.patches:
            p.start()
            self.addCleanup(p.stop)

    def check(self):
        self.path.write_text(json.dumps(self.data))
        return validate_build(self.path, self.root)

    def test_complete_current_input_set_accepted(self):
        _, objects = self.check()
        self.assertEqual(objects, [self.obj])

    def test_partial_source_set_rejected(self):
        self.functions.append(dict(source_path='decomp/src/beta.c', analysis_stage='reconstructed'))
        with self.assertRaisesRegex(ValueError, 'every complete'):
            self.check()

    def test_stale_inputs_or_compiler_lock_rejected(self):
        for key in ('inputs', 'toolchain_lock'):
            original = self.data[key]
            self.data[key] = {'stale': 'hash'} if key == 'inputs' else 'wrong'
            with self.subTest(key=key), self.assertRaises(ValueError):
                self.check()
            self.data[key] = original

    def test_altered_object_rejected(self):
        raw = bytearray(self.obj.read_bytes())
        raw[60] = 0xcc
        self.obj.write_bytes(raw)
        with self.assertRaisesRegex(ValueError, 'altered'):
            self.check()

    def test_absolute_metadata_cannot_replace_code_unit(self):
        self.obj.write_bytes(metadata_object())
        self.data['objects']['decomp/src/alpha.c']['sha256'] = sha(self.obj.read_bytes())
        with self.assertRaisesRegex(ValueError, 'Metadata cannot replace'):
            self.check()

    def test_duplicate_object_paths_rejected(self):
        self.functions.append(dict(source_path='decomp/src/beta.c', analysis_stage='reconstructed'))
        self.data['objects']['decomp/src/beta.c'] = dict(self.data['objects']['decomp/src/alpha.c'])
        with self.assertRaisesRegex(ValueError, 'Duplicate'):
            self.check()

    def test_failed_compilation_rejected(self):
        self.data['objects']['decomp/src/alpha.c']['exit_code'] = 2
        with self.assertRaisesRegex(ValueError, 'failed compilation'):
            self.check()


class PreparedArgumentTests(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.directory = Path(temporary.name)
        self.arguments = ['/NOLOGO', '/INCLUDE:__pctype', 'Z:\\Café\\game.obj']
        (self.directory / 'arguments.json').write_text(json.dumps(self.arguments))
        (self.directory / 'link.rsp').write_bytes(response_bytes(self.arguments))
        self.hashes = {str(p): sha(p.read_bytes()) for p in self.directory.iterdir()}

    def test_exact_argv_and_response_are_bound(self):
        self.assertEqual(prepared_arguments(self.directory, self.hashes), self.arguments)

    def test_each_argument_artifact_must_be_bound(self):
        for name in ('arguments.json', 'link.rsp'):
            hashes = dict(self.hashes)
            del hashes[str(self.directory / name)]
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'argument binding'):
                prepared_arguments(self.directory, hashes)

    def test_changed_json_or_response_is_rejected(self):
        for name in ('arguments.json', 'link.rsp'):
            path = self.directory / name
            original = path.read_bytes()
            path.write_bytes(original + b' ')
            with self.subTest(name=name), self.assertRaisesRegex(ValueError, 'argument binding'):
                prepared_arguments(self.directory, self.hashes)
            path.write_bytes(original)

    def test_individually_hashed_but_inconsistent_argv_is_rejected(self):
        path = self.directory / 'arguments.json'
        path.write_text(json.dumps(self.arguments + ['/INCLUDE:_different']))
        self.hashes[str(path)] = sha(path.read_bytes())
        with self.assertRaisesRegex(ValueError, 'response disagree'):
            prepared_arguments(self.directory, self.hashes)

    def test_nonlist_or_ambiguous_response_arguments_are_rejected(self):
        for arguments in ({'option': '/NOLOGO'}, [], [1], ['/NOLOGO\n/NODEFAULTLIB'], ['bad"quote']):
            with self.subTest(arguments=arguments), self.assertRaisesRegex(ValueError, 'argument list'):
                response_bytes(arguments)


if __name__ == '__main__':
    unittest.main()
