import struct
import sys
import unittest
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import pefile
from file_sound_storage import FIELDS, OWNER, READERS, START, verify_linked
from windows_tracking import load_target


class FileSoundStorageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.pe = pefile.PE(data=cls.original)
        cls.symbols = {name: dict(owner=OWNER, address=START + offset, function=False)
                       for name, offset in FIELDS.items()}
        cls.symbols.update({name: dict(owner='audio.obj', address=0x400000 + rva, function=True)
                            for name, (rva, _) in READERS.items()})

    def test_original_status_and_readers(self):
        proof = verify_linked(self.original, self.original, self.symbols)
        self.assertEqual((proof['initialized_bytes'], proof['status_readers'],
                          proof['status_references']), (200, 7, 11))

    def test_preserve_version_fields_state_and_alignment(self):
        for offset in (20, 27, 28, 32, 38, 39):
            with self.subTest(offset=offset):
                changed = bytearray(self.original)
                changed[self.pe.get_offset_from_rva(START - 0x400000 + offset)] ^= 1
                with self.assertRaisesRegex(ValueError, 'command bytes'):
                    verify_linked(self.original, bytes(changed), self.symbols)

    def test_reject_reference_to_adjacent_version(self):
        changed = bytearray(self.original)
        struct.pack_into('<I', changed, self.pe.get_offset_from_rva(0x577a2), START + 32)
        with self.assertRaisesRegex(ValueError, 'initialized-sound operand'):
            verify_linked(self.original, bytes(changed), self.symbols)

    def test_completion_requires_the_storage_producer(self):
        from workflow import check_file_sound_storage
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'tools').mkdir()
            (root / 'tools/file_sound_storage.py').write_text('')
            with self.assertRaisesRegex(ValueError, 'producer or checker'):
                check_file_sound_storage(root, {'artifacts': {}})
