from pathlib import Path
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from menu_texture_paths import (LOADERS, RESOURCE_FRAMES, SHADE_OFFSET, TEXTURES,
                               verify_linked, verify_resource_frames)
from windows_tracking import load_target


class MenuTexturePathTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.raw = load_target()
        cls.pe = pefile.PE(data=cls.raw)
        cls.symbols = {n: dict(address=va, owner='menu.obj', function=True)
                       for n, (va, _) in LOADERS.items()}
        for n, va in (('_g_menuTextureFilePaths', TEXTURES), ('_g_menuCanadaShadeFile', TEXTURES + SHADE_OFFSET)):
            cls.symbols[n] = dict(address=va, owner='menu.obj', function=False)

    def test_original_layout(self):
        report = verify_linked(self.raw, self.raw, self.symbols)
        self.assertEqual(report['verified_bytes'], 425)

    def test_rejects_split_paths(self):
        symbols = dict(self.symbols)
        symbols['_g_menuCanadaShadeFile'] = dict(symbols['_g_menuCanadaShadeFile'], address=TEXTURES + 404)
        with self.assertRaisesRegex(ValueError, 'follow'):
            verify_linked(self.raw, self.raw, symbols)

    def test_rejects_changed_filename_padding_or_end_pointer(self):
        for rva in (0x921a8, 0x921a8 + 49, 0x92338, 0xcdcf):
            with self.subTest(rva=rva):
                raw = bytearray(self.raw)
                raw[self.pe.get_offset_from_rva(rva)] ^= 1
                with self.assertRaises(ValueError):
                    verify_linked(self.raw, bytes(raw), self.symbols)

    def test_original_resource_frames(self):
        symbols = {k: dict(address=0x400000 + row[0], owner='menu.obj', function=True)
                   for k, row in RESOURCE_FRAMES.items()}
        self.assertEqual(verify_resource_frames(self.raw, self.raw, symbols)['functions'], 3)

    def test_placeholder_resource_frame_fails(self):
        from windows_debug import FPO
        symbols = {k: dict(address=0x400000 + row[0], owner='menu.obj', function=True)
                   for k, row in RESOURCE_FRAMES.items()}
        frame = FPO.pack(*RESOURCE_FRAMES['_Menu_LoadTexturePages'])
        directory = next(d.struct for d in self.pe.DIRECTORY_ENTRY_DEBUG if d.struct.Type == 3)
        start = directory.PointerToRawData
        at = self.raw.index(frame, start, start + directory.SizeOfData)
        raw = bytearray(self.raw)
        raw[at + 14:at + 16] = bytes(2)
        with self.assertRaises(ValueError):
            verify_resource_frames(self.raw, bytes(raw), symbols)
