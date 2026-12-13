from pathlib import Path
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from dispatcher_frame import ORIGINAL, verify_linked
from windows_tracking import load_target


class DispatcherFrameTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original)
        cls.labels = {name: {'address': va} for name, va in ORIGINAL.items()}

    def test_original_menu_slot_and_tick_comparisons(self):
        result = verify_linked(self.original, self.original, self.labels)
        self.assertEqual(result['stack_window_bytes'], 100)
        self.assertEqual(result['tick_operand_rvas'], [0x17804, 0x17931, 0x1796f, 0x1798f])

    def test_different_slot_and_changed_threshold_fail(self):
        for rva, value in [(0x17332, 0x18), (0x797ce, 0)]:
            with self.subTest(rva=rva):
                raw = bytearray(self.original)
                raw[self.image.get_offset_from_rva(rva)] = value
                with self.assertRaises(ValueError):
                    verify_linked(self.original, bytes(raw), self.labels)
