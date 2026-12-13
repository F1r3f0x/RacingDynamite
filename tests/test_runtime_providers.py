"""External CRT ownership cannot become game source or inferred address evidence."""
from copy import deepcopy
import json
from pathlib import Path
import sys
import tempfile
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import runtime_providers as providers
from matching_build import ROOT
from windows_tracking import inventory, load_target, source_inventory


class RuntimeProviderTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.rows = inventory(ROOT)
        cls.recipe = providers.load(ROOT)
        cls.original = load_target(ROOT)[1]

    def fixture(self, recipe=None):
        tmp = tempfile.TemporaryDirectory(); self.addCleanup(tmp.cleanup)
        root = Path(tmp.name); (root / 'decomp').mkdir()
        evidence = {self.recipe['evidence'], *(r['member_evidence'] for r in self.recipe['functions'])}
        for name in evidence:
            output = root / name; output.parent.mkdir(parents=True, exist_ok=True)
            output.write_bytes((ROOT / name).read_bytes())
        (root / 'decomp/target.json').write_bytes((ROOT / 'decomp/target.json').read_bytes())
        path = root / providers.RECIPE
        path.write_text(json.dumps(self.recipe if recipe is None else recipe))
        return root

    def test_all_crt_functions_are_external_and_absent_from_source_queue(self):
        external = [f for f in self.rows if f['classification'] == 'crt']
        self.assertEqual(len(external), len(self.recipe['functions']))
        self.assertTrue(all(f['runtime_provider'] and f['analysis_stage'] == 'analyzed'
                            and f['source_path'] is None for f in external))
        active = source_inventory(ROOT)
        self.assertEqual({f['rva'] for f in active},
                         {f['rva'] for f in self.rows if f['classification'] != 'crt'})

    def test_target_schema_and_evidence_are_mandatory(self):
        for key, value in [('schema_version', 999), ('target_sha256', '0' * 64),
                           ('evidence', 'docs/missing-external-evidence.md')]:
            recipe = deepcopy(self.recipe); recipe[key] = value
            with self.subTest(key=key), self.assertRaises(ValueError):
                providers.load(self.fixture(recipe))
        recipe = deepcopy(self.recipe); recipe['guessed_address'] = 0x400000
        with self.assertRaises(ValueError): providers.load(self.fixture(recipe))

    def test_original_name_abi_ranges_and_fingerprints_cannot_change(self):
        index = next(i for i, f in enumerate(self.rows) if f['classification'] == 'crt')
        for key, value in [('symbol_name', 'invented'), ('abi', 'wrong'), ('byte_size', 1),
                           ('code_ranges', []), ('routine_sha256', '0' * 64),
                           ('routine_hash_format', 'invented')]:
            rows = deepcopy(self.rows); rows[index][key] = value
            with self.subTest(key=key), self.assertRaises(ValueError):
                providers.annotate(rows, ROOT)

    def test_game_classification_and_manual_source_assignments_rejected(self):
        index = next(i for i, f in enumerate(self.rows) if f['classification'] == 'crt')
        for changes in [dict(classification='game'), dict(analysis_stage='reconstructed'),
                        dict(source_path='decomp/src/menu.c')]:
            rows = deepcopy(self.rows); rows[index].update(changes)
            with self.subTest(changes=changes), self.assertRaises(ValueError):
                providers.annotate(rows, ROOT)

    def test_missing_duplicate_and_unknown_provider_rows_rejected(self):
        for fault in ['missing', 'duplicate', 'unknown']:
            recipe = deepcopy(self.recipe)
            if fault == 'missing': recipe['functions'].pop()
            elif fault == 'duplicate': recipe['functions'].append(deepcopy(recipe['functions'][0]))
            else: recipe['functions'][0]['rva'] = 0xffffffff
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                providers.annotate(deepcopy(self.rows), self.fixture(recipe))

    def test_missing_member_evidence_cannot_establish_a_provider(self):
        recipe = deepcopy(self.recipe)
        recipe['functions'][0]['member_evidence'] = 'docs/no-such-member.md'
        with self.assertRaises(ValueError):
            providers.annotate(deepcopy(self.rows), self.fixture(recipe))

    def test_every_physical_region_authenticates_whole_original_bytes(self):
        regions = providers.physical_regions(ROOT, self.original)
        self.assertEqual(len(regions), len(self.recipe['physical_regions']))
        self.assertEqual([(r['rva'], r['byte_size']) for r in regions],
                         [(r['rva'], r['byte_size']) for r in self.recipe['physical_regions']])
        self.assertEqual([r for r in regions if r['symbol'] == '_g_crtSehTextMarker'],
                         [dict(rva=0x6f114, byte_size=8, symbol='_g_crtSehTextMarker')])

    def test_physical_extent_hash_order_and_overlap_changes_rejected(self):
        for fault in ['hash', 'extent', 'overlap', 'section', 'unknown_field']:
            recipe = deepcopy(self.recipe); row = recipe['physical_regions'][1]
            if fault == 'hash': row['sha256'] = '0' * 64
            elif fault == 'extent': row['byte_size'] += 1
            elif fault == 'overlap': row['rva'] = recipe['physical_regions'][0]['rva']
            elif fault == 'section': row['rva'] = 0x7c000
            else: row['copied_payload'] = 'forbidden'
            with self.subTest(fault=fault), self.assertRaises(ValueError):
                providers.physical_regions(self.fixture(recipe), self.original)

    def test_changed_binary_cannot_supply_physical_coverage(self):
        with self.assertRaisesRegex(ValueError, 'target differs'):
            providers.physical_regions(ROOT, self.original[:-1])


if __name__ == '__main__':
    unittest.main()
