"""Matching migration, historical evidence isolation and freshness tests."""
import copy
import json
from pathlib import Path
import sqlite3
import sys
import tempfile
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import windows_tracking as tracking
from matching_build import input_hashes
from matching_fixture import fixture

class MatchingTrackingTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory(); self.addCleanup(self.temp.cleanup)
        self.root=Path(self.temp.name); fixture(self.root)
        tracking.migrate(self.root)
        self.artifact=self.root/'build/matching/test/object.obj'
        self.artifact.parent.mkdir(parents=True)
        self.artifact.write_bytes(b'explicit test fixture, not compiler output')
        target,_=tracking.load_target(self.root)
        self.report=dict(schema_version=1,target_sha256=target['sha256'].lower(),inputs=input_hashes(self.root),
                         inventory_sha256=tracking.inventory_hash(self.root),
                         artifacts={'build/matching/test/object.obj':tracking.sha(self.artifact.read_bytes())},
                         functions=[dict(rva=0x1080,state='different',reason='test fixture')])
    def state(self):
        return tracking.snapshot(self.root)['functions'][0]['matching']['state']
    def test_migration_idempotent_preserves_inventory(self):
        before=tracking.inventory(self.root)
        self.assertFalse(tracking.migrate(self.root))
        self.assertEqual(tracking.inventory(self.root),before)
    def test_old_exact_annotation_is_unreviewed(self):
        self.assertEqual(self.state(),'unreviewed')
    def test_genuine_record_roundtrip(self):
        tracking.record_matching(self.report,self.root)
        self.assertEqual(self.state(),'different')
        tracking.export(self.root); tracking.export(self.root,check=True)
    def test_form_accounting_is_recomputed_from_source_not_report_labels(self):
        (self.root/'decomp/src/mem.c').write_text('// @original Foo (IGN_WIN.EXE @ 0x00401080, unknown)\n__declspec(naked) int Foo(void) { __asm ret }\n')
        self.report['inputs']=input_hashes(self.root)
        self.report['functions'][0].update(state='relocation_match',implementation=dict(form='c'))
        tracking.record_matching(self.report,self.root)
        data=tracking.snapshot(self.root)
        self.assertEqual(data['functions'][0]['implementation']['form'],'assembly')
        self.assertEqual(data['summary']['implementation_forms']['c']['matching_functions'],0)
        self.assertEqual(data['summary']['implementation_forms']['assembly']['matching_functions'],1)
    def test_changed_source_stales_result(self):
        tracking.record_matching(self.report,self.root)
        (self.root/'decomp/src/mem.c').write_text('changed source')
        self.assertEqual(self.state(),'unreviewed')
    def test_newer_stale_report_keeps_precedence_without_reading_its_object(self):
        source = self.root/'decomp/src/mem.c'
        original = source.read_bytes()
        tracking.record_matching(self.report, self.root)
        source.write_text('changed source')
        obsolete = self.artifact.with_name('obsolete.obj')
        obsolete.write_bytes(b'newer fixture')
        newer = copy.deepcopy(self.report)
        newer.update(inputs=input_hashes(self.root),
                     artifacts={obsolete.relative_to(self.root).as_posix(): tracking.sha(obsolete.read_bytes())})
        newer['functions'][0]['state'] = 'blocked'
        tracking.record_matching(newer, self.root)
        source.write_bytes(original)

        read_bytes = Path.read_bytes
        reads = []
        def checked_read(path):
            reads.append(path)
            return read_bytes(path)
        with patch.object(Path, 'read_bytes', checked_read):
            fn = next(row for row in tracking.snapshot(self.root)['functions'] if row['rva'] == 0x1080)
        self.assertIn(self.artifact, reads)
        self.assertNotIn(obsolete, reads)
        self.assertEqual(fn['matching']['state'], 'unreviewed')
        self.assertEqual(fn['historical_matching_state'], 'blocked')

    def test_changed_toolchain_lock_stales_result(self):
        tracking.record_matching(self.report,self.root)
        (self.root/'decomp/toolchain.lock.json').write_text('{"changed":true}')
        self.assertEqual(self.state(),'unreviewed')
    def test_changed_import_recipe_stales_result(self):
        tracking.record_matching(self.report,self.root)
        (self.root/'decomp/imports.json').write_text('{"changed":true}')
        self.assertEqual(self.state(),'unreviewed')
    def test_native_scratch_recipes_are_bound_as_matching_inputs(self):
        paths = [self.root/'decomp'/name for name in (
            'input_gear_state.json', 'input_axis_state.json', 'input_timer_state.json',
            'lisa_perspective_state.json', 'lisa_flat_tail_state.json', 'renderer_sprite_scratch.json')]
        for path in paths:
            path.write_text('{"fixture":1}')
        self.report['inputs'] = input_hashes(self.root)
        tracking.record_matching(self.report, self.root)
        self.assertEqual(self.state(), 'different')
        for path in paths:
            path.write_text('{"fixture":2}')
            with self.subTest(recipe=path.name):
                self.assertEqual(self.state(), 'unreviewed')
            path.write_text('{"fixture":1}')
    def test_changed_artifact_stales_result(self):
        tracking.record_matching(self.report,self.root)
        self.artifact.write_bytes(b'changed')
        self.assertEqual(self.state(),'unreviewed')
    def test_initializer_debug_component_is_hash_bound_and_partial_inputs_fail(self):
        recipe = self.root/'decomp/lisa_initializer_debug.json'
        helper = self.root/'tools/lisa_initializer_debug.py'
        helper.parent.mkdir(exist_ok=True)
        recipe.write_text('{"fixture":1}')
        with self.assertRaises(FileNotFoundError): input_hashes(self.root)
        helper.write_text('# test fixture')
        self.report['inputs'] = input_hashes(self.root)
        tracking.record_matching(self.report, self.root)
        self.assertEqual(self.state(), 'different')
        recipe.write_text('{"fixture":2}')
        self.assertEqual(self.state(), 'unreviewed')
        recipe.unlink()
        with self.assertRaises(FileNotFoundError): input_hashes(self.root)
    def test_missing_artifact_stales_result(self):
        tracking.record_matching(self.report,self.root)
        self.artifact.unlink()
        self.assertEqual(self.state(),'unreviewed')
    def test_graphics_fpo_component_is_hash_bound_and_partial_inputs_fail(self):
        recipe = self.root/'decomp/graphics_fpo_parameters.json'
        helper = self.root/'tools/graphics_fpo_parameters.py'
        helper.parent.mkdir(exist_ok=True)
        recipe.write_text('{"fixture":1}')
        with self.assertRaises(FileNotFoundError): input_hashes(self.root)
        helper.write_text('# test fixture')
        self.report['inputs'] = input_hashes(self.root)
        tracking.record_matching(self.report,self.root)
        self.assertEqual(self.state(),'different')
        recipe.write_text('{"fixture":2}')
        self.assertEqual(self.state(),'unreviewed')
        recipe.unlink()
        with self.assertRaises(FileNotFoundError): input_hashes(self.root)
    def test_inventory_change_stales_result(self):
        tracking.record_matching(self.report,self.root)
        with tracking.connect(self.root,True) as conn:
            conn.execute("UPDATE functions SET symbol_name='Changed' WHERE rva=4224")
        self.assertEqual(self.state(),'unreviewed')
    def test_stale_input_record_rejected(self):
        (self.root/'decomp/src/mem.c').write_text('changed')
        with self.assertRaisesRegex(ValueError,'Inputs changed'):
            tracking.record_matching(self.report,self.root)
    def test_bad_target_rejected(self):
        self.report['target_sha256']='0'*64
        with self.assertRaisesRegex(ValueError,'target'):
            tracking.record_matching(self.report,self.root)
    def test_exact_image_claim_rejected(self):
        self.report['functions'][0]['state']='exact_image'
        with self.assertRaises(ValueError):
            tracking.record_matching(self.report,self.root)
    def test_duplicate_rva_rejected(self):
        self.report['functions']*=2
        with self.assertRaises(ValueError):
            tracking.record_matching(self.report,self.root)
    def test_missing_artifact_record_rejected(self):
        self.artifact.unlink()
        with self.assertRaises(OSError):
            tracking.record_matching(self.report,self.root)
    def test_unknown_target_migration_refuses_reset(self):
        with tracking.connect(self.root,True) as conn:
            conn.execute("UPDATE metadata SET value='wrong' WHERE key='target_sha256'")
        before=(self.root/'database/decomp.db').read_bytes()
        with self.assertRaises(ValueError):
            tracking.migrate(self.root)
        self.assertEqual(before,(self.root/'database/decomp.db').read_bytes())

if __name__=='__main__': unittest.main()
