import copy
import json
import sys
import unittest
import os
import subprocess
import tempfile
from pathlib import Path

import pefile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from matching_core import Coff
from vendor_common_layout import START, verify_zero_domain
from windows_tracking import load_target
import windows_zero_fill as zero


class FontRuntimeDomainTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.original = load_target()[1]
        cls.recipe = json.loads((ROOT / zero.RECIPE).read_text())

    def test_game_tail_and_runtime_common_cover_complete_numeric_source(self):
        recipe = self.recipe
        object_data = zero.render(recipe)
        sections = Coff(object_data).sections
        report = zero.validate_object(object_data, recipe)
        self.assertEqual([section['size'] for section in sections], [160, 1630304])
        self.assertEqual(report['default_runtime_zero_bytes'], 4384)
        self.assertEqual(sum(section['size'] for section in sections) + 4384, recipe['region_bytes'])
        self.assertEqual(verify_zero_domain(pefile.PE(data=self.original), 0x4bcd60,
                         0x4bce00, 0x63f2e0, START)['loader_zero_bytes'], 1634688)

    def test_rejects_game_alias_in_runtime_or_changed_font_extent(self):
        for name, address in (('_g_fonts', 0x23f2df), ('_g_voicePool', 0x24ae60)):
            recipe = copy.deepcopy(self.recipe)
            recipe['aliases'][name]['rva'] = address
            with self.subTest(name=name), self.assertRaises(ValueError):
                zero.render(recipe)

    def test_rejects_duplicate_allocation_or_nonzero_raw_prefix(self):
        pe = pefile.PE(data=self.original)
        with self.assertRaisesRegex(ValueError, 'boundaries'):
            verify_zero_domain(pe, 0x4bcd60, 0x4bce00, 0x63f2e0, START + 4384)
        raw = bytearray(self.original)
        raw[pe.get_offset_from_rva(0xbcd60) + 159] = 1
        with self.assertRaisesRegex(ValueError, 'Nonzero'):
            verify_zero_domain(pefile.PE(data=bytes(raw)), 0x4bcd60, 0x4bce00, 0x63f2e0, START)

    def test_completion_rejects_an_adopted_recipe_downgrade(self):
        recipe = copy.deepcopy(self.recipe)
        recipe['schema_version'] = 1
        recipe.pop('runtime_common_rva')
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / 'tools').mkdir()
            (root / 'decomp').mkdir()
            (root / 'tools/vendor_common_layout.py').write_text('')
            (root / zero.RECIPE).write_text(json.dumps(recipe))
            with self.assertRaisesRegex(ValueError, 'requires zero-region recipe version 2'):
                zero.authenticate(root)

    def test_staged_adopted_checker_and_recipe_cannot_disappear(self):
        from workflow import legacy_staged_check as staged_check
        for fault in ('checker', 'recipe'):
            with self.subTest(fault=fault), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                env = dict(os.environ, GIT_CONFIG_GLOBAL=os.devnull, GIT_CONFIG_NOSYSTEM='1')
                def git(*args):
                    subprocess.run(['git', '-C', str(root), '-c', 'user.name=Fixture',
                                    '-c', 'user.email=fixture@example.invalid', '-c', 'commit.gpgsign=false',
                                    *args], env=env, check=True, capture_output=True)
                git('init')
                for name in ('tools/vendor_common_layout.py', 'tools/vendor_runtime.py',
                             'tools/windows_zero_fill.py', 'decomp/metadata/windows_zero_fill.c',
                             'decomp/include/windows_zero_fill.h', zero.RECIPE):
                    path = root / name
                    path.parent.mkdir(parents=True, exist_ok=True)
                    path.write_text(json.dumps({'schema_version': 2}) if name == zero.RECIPE else '')
                git('add', '.')
                git('commit', '-m', 'fixture')
                if fault == 'checker':
                    git('rm', '--cached', 'tools/vendor_common_layout.py')
                    message = 'Adopted runtime common layout is missing from index'
                else:
                    (root / zero.RECIPE).write_text(json.dumps({'schema_version': 1}))
                    git('add', zero.RECIPE)
                    message = 'Adopted runtime common ownership cannot downgrade its recipe'
                with self.assertRaisesRegex(ValueError, message):
                    staged_check(root)
