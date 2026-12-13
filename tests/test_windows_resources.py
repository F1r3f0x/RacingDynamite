"""The resource check covers directory metadata, asset bytes and file padding."""
from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from windows_resources import resource_layout, validate_linked
from windows_tracking import load_target


class ResourceSectionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.layout = resource_layout(cls.original)
        image = pefile.PE(data=cls.original)
        cls.section = next(s for s in image.sections if s.Name.startswith(b'.rsrc'))

    def test_original_identities_and_complete_extent(self):
        proof = validate_linked(self.original, self.original)
        self.assertEqual((proof['resources'], proof['virtual_bytes'], proof['file_bytes']),
                         (10, 28076, 28160))
        self.assertEqual(len(self.layout.timestamps), 10)

    def test_timestamps_payloads_and_padding_are_all_checked(self):
        for offset in (4, self.layout.leaves[0][0], len(self.layout.raw) - 1):
            with self.subTest(offset=offset):
                changed = bytearray(self.original)
                changed[self.section.PointerToRawData + offset] ^= 1
                with self.assertRaisesRegex(ValueError, 'Complete linked resource section'):
                    validate_linked(self.original, bytes(changed))

    def test_leaf_may_not_point_outside_resources(self):
        changed = bytearray(self.original)
        field = self.layout.leaves[0][2]
        struct.pack_into('<I', changed, self.section.PointerToRawData + field, 0x1000)
        with self.assertRaises(ValueError):
            validate_linked(self.original, bytes(changed))
