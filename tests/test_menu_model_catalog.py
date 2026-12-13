from pathlib import Path
import struct
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from menu_model_catalog import verify_linked
from windows_tracking import load_target


class ModelCatalogTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.raw = load_target()
        cls.pe = pefile.PE(data=cls.raw)
        cls.symbols = {name: dict(address=address, owner=owner, function=function)
                       for name, address, owner, function in (
                           ('_Menu_AddItemGroup', 0x401a50, 'menu.obj', True),
                           ('_Menu_CountGroupItems', 0x401e90, 'menu.obj', True),
                           ('_Lisa_InitSpatialGrid', 0x446ca0, 'lisa3d.obj', True),
                           ('next', 0x446d90, 'lisa3d.obj', True),
                           ('_g_lisaFreeObjectSlots', 0x63c5c0, 'windows_zero_fill.obj', False))}

    def test_authentic_catalog(self):
        self.assertEqual(verify_linked(self.raw, self.raw, self.symbols)['verified_operands'], 4)

    def test_detached_or_reversed_catalog_access(self):
        for rva in (0x1cc1, 0x1dd0, 0x46d0a, 0x46d1b):
            with self.subTest(rva=rva):
                raw = bytearray(self.raw)
                struct.pack_into('<I', raw, self.pe.get_offset_from_rva(rva), 0x63c5c4)
                with self.assertRaisesRegex(ValueError, 'reference count'):
                    verify_linked(self.raw, bytes(raw), self.symbols)
        raw = bytearray(self.raw)
        raw[self.pe.get_offset_from_rva(0x46d09)] = 0xa1
        with self.assertRaisesRegex(ValueError, 'load or store'):
            verify_linked(self.raw, bytes(raw), self.symbols)
