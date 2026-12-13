"""Reject loader resolutions that do not use the complete locked runtime."""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from run_pinned_renderer import digest, verify_loaded


class PinnedRendererRuntimeTests(unittest.TestCase):
    def test_soname_resolves_to_authenticated_contents(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            library = root / 'library.1.5'; library.write_bytes(b'locked runtime')
            alias = root / 'library.1'; alias.symlink_to(library.name)
            expected = {str(library): digest(library)}
            verify_loaded(f'library.1 => {alias} (0x1234)\n', expected)
            library.write_bytes(b'changed runtime')
            with self.assertRaises(ValueError):
                verify_loaded(f'library.1 => {alias} (0x1234)\n', expected)

    def test_missing_dependency_is_rejected(self):
        with self.assertRaises(ValueError):
            verify_loaded('linux-vdso.so.1 (0x1234)\n', {'/locked/library': '0' * 64})

    def test_foreign_dependency_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            foreign = Path(directory) / 'foreign.so'; foreign.write_bytes(b'foreign')
            with self.assertRaises(ValueError):
                verify_loaded(f'foreign.so => {foreign} (0x1234)\n', {})
