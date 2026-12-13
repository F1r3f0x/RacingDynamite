import sys
import unittest
from pathlib import Path

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import lisa_command_tables as tables
from windows_tracking import inventory, load_target


class RasterCommandTableTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        image = pefile.PE(data=load_target()[1])
        base = image.OPTIONAL_HEADER.ImageBase
        cls.start = base + tables.HUB_RVA
        cls.body = image.get_data(tables.HUB_RVA, 250)
        cls.entries = tables.read_table(image, tables.TABLE_RVA)[:23]
        cls.addresses = {'_' + f['symbol_name']: base + f['rva'] for f in inventory()}

    def test_original_calls_and_exits(self):
        tables.verify_entries(self.body, self.start, self.entries, self.addresses, original=True)

    def test_substituted_threaded_entry(self):
        changed = list(self.entries)
        changed[1] = changed[2]
        with self.assertRaisesRegex(ValueError, 'threaded raster entry'):
            tables.verify_entries(self.body, self.start, changed, self.addresses, original=True)

    def test_second_perspective_slot(self):
        changed = list(self.entries)
        changed[21] = changed[19]
        with self.assertRaisesRegex(ValueError, 'call or continuation'):
            tables.verify_entries(self.body, self.start, changed, self.addresses, original=True)

    def test_line_banks_and_operands(self):
        from lisa_line_tables import BANKS, verify_linked
        original = load_target()[1]
        image = pefile.PE(data=original)
        symbols = {name: dict(address=address, owner='lisa3d.obj', function=True)
                   for name, address in ((tables.HUB, self.start),
                                         ('_Lisa_RasterPacketLoop', self.start + tables.LOOP))}
        for style, rva, _, bank_rva in BANKS:
            symbols['_Lisa_DrawRaster' + style + 'Line'] = dict(
                address=0x400000 + rva, owner='lisa3d.obj', function=True)
            symbols['_g_lisa' + style + 'LineTables'] = dict(
                address=0x400000 + bank_rva, owner='lisa_line_tables.obj', function=False)
        self.assertEqual(verify_linked(original, original, symbols), {
            style: dict(table_bytes=16080, highlow_relocations=4016, indexed_jumps=4)
            for style, _, _, _ in BANKS})
        for rva in (0xabeb0, 0xabeb4, 0x4f3d4, 0xafe06, 0xafe0a, 0xb26ea,
                    0x5181c, 0x518d4, 0xb654c, 0xb6550, 0x54a9f):
            with self.subTest(rva=rva):
                changed = bytearray(original)
                changed[image.get_offset_from_rva(rva)] ^= 4
                with self.assertRaises(ValueError):
                    verify_linked(original, bytes(changed), symbols)
