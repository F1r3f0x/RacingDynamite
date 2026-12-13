import json
from pathlib import Path
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import keyboard_format as keyboard
from windows_tracking import ROOT, load_target


class KeyboardFormatTests(unittest.TestCase):
    def test_complete_original_extent_and_interior_record(self):
        _, original = load_target()
        defs = json.loads((ROOT / 'decomp/matching.json').read_text())['global_symbols']
        region = keyboard.order_region(original, defs)
        self.assertEqual(region, dict(symbol=keyboard.FORMAT, rva=0x77760, byte_size=4120))
        pe = pefile.PE(data=original, fast_load=True)
        corrupted = bytearray(original)
        corrupted[pe.get_offset_from_rva(region['rva'] + 137*16 + 12)] ^= 1
        with self.assertRaisesRegex(ValueError, 'Keyboard data'):
            keyboard.order_region(bytes(corrupted), defs)
