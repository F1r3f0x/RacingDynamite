import json
from pathlib import Path
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import hud_asset_tables as hud
from windows_tracking import ROOT, load_target


class HudAssetTableTests(unittest.TestCase):
    def test_final_rectangle_and_table_stride(self):
        _, raw = load_target()
        defs = json.loads((ROOT / 'decomp/matching.json').read_text())['global_symbols']
        symbols = {name: dict(address=defs[name]['va'], owner='race.obj', function=False)
                   for name in hud.TABLES}
        proof = hud.verify_linked(raw, raw, defs, symbols)
        self.assertEqual(proof['verified_bytes'], 1728)
        pe = pefile.PE(data=raw, fast_load=True)
        corrupted = bytearray(raw)
        corrupted[pe.get_offset_from_rva(0x97ba8)] ^= 1
        with self.assertRaisesRegex(ValueError, 'contents differ'):
            hud.verify_linked(raw, bytes(corrupted), defs, symbols)
        symbols[hud.TABLES[1]]['address'] -= 16
        with self.assertRaisesRegex(ValueError, 'contiguous'):
            hud.verify_linked(raw, raw, defs, symbols)
