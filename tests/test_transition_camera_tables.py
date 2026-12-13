import copy
from pathlib import Path
import sys
from types import SimpleNamespace
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from transition_wave_frames import CAMERA_TABLES, verify_camera_tables
from windows_tracking import load_target


class CameraTableStorageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, original = load_target()
        cls.image = pefile.PE(data=original, fast_load=True)

    def setUp(self):
        start = CAMERA_TABLES[0][1]
        payload = b'\0' * 8 + self.image.get_data(start, 240)
        self.coff = SimpleNamespace(
            symbols={index: dict(name=name, section=1, value=rva - start + 8)
                     for index, (name, rva, _) in enumerate(CAMERA_TABLES)},
            sections=[dict(flags=0xc0400040, data=payload, relocations=[])])
        self.addresses = {name: self.image.OPTIONAL_HEADER.ImageBase + rva
                          for name, rva, _ in CAMERA_TABLES}

    def check(self, coff=None):
        verify_camera_tables(self.coff if coff is None else coff, self.image, self.addresses)

    def test_accepts_the_entire_initialized_writable_span(self):
        self.check()

    def test_rejects_a_changed_byte_in_each_complete_table(self):
        for index, (_, _, size) in enumerate(CAMERA_TABLES):
            with self.subTest(table=index):
                changed = copy.deepcopy(self.coff)
                data = bytearray(changed.sections[0]['data'])
                data[changed.symbols[index]['value'] + size - 1] ^= 1
                changed.sections[0]['data'] = bytes(data)
                with self.assertRaisesRegex(ValueError, 'storage'):
                    self.check(changed)

    def test_rejects_a_moved_field_or_pointer_initializer(self):
        moved = copy.deepcopy(self.coff)
        moved.symbols[1]['value'] += 8
        with self.assertRaisesRegex(ValueError, 'storage'):
            self.check(moved)
        self.coff.sections[0]['relocations'] = [(200, '_foreign_pointer', 6)]
        with self.assertRaisesRegex(ValueError, 'storage'):
            self.check()

    def test_rejects_readonly_code_or_duplicate_backing(self):
        for flags in (0x40400040, 0xe0400060):
            with self.subTest(flags=flags):
                changed = copy.deepcopy(self.coff)
                changed.sections[0]['flags'] = flags
                with self.assertRaisesRegex(ValueError, 'storage'):
                    self.check(changed)
        self.coff.symbols[3] = copy.deepcopy(self.coff.symbols[0])
        with self.assertRaisesRegex(ValueError, 'definition'):
            self.check()

    def test_rejects_a_linked_pointer_fixup_in_numeric_storage(self):
        image = copy.copy(self.image)
        image.parse_data_directories = lambda **kwargs: None
        image.DIRECTORY_ENTRY_BASERELOC = [SimpleNamespace(entries=[
            SimpleNamespace(type=3, rva=CAMERA_TABLES[0][1] + 4)])]
        with self.assertRaisesRegex(ValueError, 'base relocation'):
            verify_camera_tables(self.coff, image, self.addresses)


if __name__ == '__main__':
    unittest.main()
