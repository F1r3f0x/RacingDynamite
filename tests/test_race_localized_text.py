from pathlib import Path
import sys
import unittest

import pefile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from race_localized_text import CD_SCALE, FACTOR, MENU_TEXT, TABLES, verify_asset_directories, verify_linked
from windows_tracking import inventory, load_target


class RaceLocalizedTextTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        _, cls.original = load_target()
        cls.image = pefile.PE(data=cls.original)
        cls.symbols = {name: dict(function=False, owner=owner, address=va)
                       for name, owner, va, _ in (*TABLES, FACTOR, CD_SCALE)}
        cls.symbols[MENU_TEXT] = dict(function=False, owner="menu.obj", address=0x47c680)

    def test_complete_span_and_scale(self):
        self.assertEqual(verify_linked(self.original, self.original, self.symbols)['text_bytes'], 10012)
        for rva in (0x94ced, 0x94d56, 0x9544e, 0x95ed6, 0x971fb, 0x79810, 0x7d814, 0x79818):
            with self.subTest(rva=rva):
                changed = bytearray(self.original)
                changed[self.image.get_offset_from_rva(rva)] ^= 1
                with self.assertRaises(ValueError):
                    verify_linked(self.original, bytes(changed), self.symbols)

    def test_reordered_tables(self):
        a, b = TABLES[2][0], TABLES[3][0]
        symbols = {**self.symbols, a: self.symbols[b], b: self.symbols[a]}
        with self.assertRaisesRegex(ValueError, 'spacing'):
            verify_linked(self.original, self.original, symbols)

    def test_asset_directory_storage_and_consumer_routing(self):
        symbols = {name: dict(function=False, owner='race.obj', address=address)
                   for name, address in (('_g_viewportScreenScaleTable', 0x4949f0),
                                         ('_g_raceAssetDirectories', 0x494a30),
                                         ('_g_raceCarDirectories494A70', 0x494a70))}
        functions = [dict(symbol='_' + f['symbol_name'], linked_va=0x400000 + f['rva'],
                          complete_bytes=f['code_ranges'][0]['byte_size'])
                     for f in inventory() if f['rva'] in (0x3e2a0, 0x19bd0, 0x19d10, 0x1ac40, 0x1f9b0)]
        report = verify_asset_directories(self.original, self.original, symbols, functions)
        self.assertEqual(report, dict(initialized_bytes=227, consumers=5, highlow_operands=20))
        for rva in (0x949f7, 0x3e2ff, 0x94a4f, 0x1ac4a, 0x1fbb5):
            with self.subTest(rva=rva):
                changed = bytearray(self.original)
                changed[self.image.get_offset_from_rva(rva)] ^= 0x20
                with self.assertRaises(ValueError):
                    verify_asset_directories(self.original, bytes(changed), symbols, functions)

    def test_spline_filename_pointer_targets_and_fill(self):
        from race_localized_text import verify_spline_path_pointers
        symbols = {name: dict(address=va, function=False, owner=owner) for name, va, owner in (
            ('_g_viewportScreenScaleTable', 0x4949f0, 'race.obj'),
            ('_g_testSplineFilenamePtr', 0x494ad4, 'race.obj'),
            ('_g_raceSettingsFilename494AD8', 0x494ad8, 'race.obj'),
            ('_g_raceLocalizedTrackNames494AE0', 0x494ae0, 'race.obj'),
            ('_g_menuSplineDumpText', 0x493c90, 'menu.obj'),
            ('_g_menuSettingsText', 0x47e940, 'menu.obj'))}
        f, = (row for row in inventory() if row['rva'] == 0x19260)
        functions = [dict(symbol='_Race_LoadSavedSettings', linked_va=0x419260, complete_bytes=f['byte_size'])]
        self.assertEqual(verify_spline_path_pointers(self.original, self.original, symbols, functions),
                         dict(pointer_cells=2, settings_code_references=4, bytes_before_track_names=240))
        for rva in (0x93cdc, 0x94ad3, 0x94ad4, 0x94ad8, 0x94adc, 0x192b7):
            with self.subTest(rva=rva):
                changed = bytearray(self.original)
                changed[self.image.get_offset_from_rva(rva)] ^= 1
                with self.assertRaises(ValueError):
                    verify_spline_path_pointers(self.original, bytes(changed), symbols, functions)

    def test_ai_tables_spacing_contents_and_tuning_consumer(self):
        from race_localized_text import verify_ai_tuning
        symbols = {name: dict(address=va, owner=owner, function=False) for name, va, owner in (
            ('_g_aiLookaheadOffsets', 0x4937c8, 'race_ai_control.obj'),
            ('_g_aiDecisionPoints', 0x4937d8, 'race_ai_control.obj'),
            ('_g_aiSpeedLimits', 0x493880, 'race_ai_control.obj'),
            ('_g_trackSplineModelTuning', 0x493960, 'track_spline_load.obj'))}
        functions = [dict(symbol='_' + f['symbol_name'], linked_va=0x400000 + f['rva'],
                          complete_bytes=f['byte_size']) for f in inventory()
                     if f['rva'] in (0x134e0, 0x14e40, 0x196a0)]
        self.assertEqual(verify_ai_tuning(self.original, self.original, symbols, functions),
                         dict(initialized_bytes=1200, tables=4, highlow_operands=42))
        for rva in (0x937d4, 0x93c77, 0x19892):
            with self.subTest(rva=rva):
                changed = bytearray(self.original)
                changed[self.image.get_offset_from_rva(rva)] ^= 1
                with self.assertRaises(ValueError):
                    verify_ai_tuning(self.original, bytes(changed), symbols, functions)
        symbols['_g_trackSplineModelTuning']['address'] += 8
        with self.assertRaises(ValueError):
            verify_ai_tuning(self.original, self.original, symbols, functions)
