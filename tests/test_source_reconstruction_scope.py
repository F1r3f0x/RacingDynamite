"""Supplied runtime code is address evidence, never source reconstruction progress."""
from copy import deepcopy
from pathlib import Path
import sys
import tempfile
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from matching_fixture import fixture
from matching_build import input_hashes
from verify_matching import run
from workflow import enforce
import windows_tracking as tracking


class SourceReconstructionScopeTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.addCleanup(self.temp.cleanup)
        self.root=Path(self.temp.name);fixture(self.root);tracking.migrate(self.root)
        artifact=self.root/'build/matching/test/object.obj';artifact.parent.mkdir(parents=True);artifact.write_bytes(b'explicit test evidence')
        target,_=tracking.load_target(self.root)
        self.report=dict(schema_version=1,target_sha256=target['sha256'].lower(),inputs=input_hashes(self.root),
            inventory_sha256=tracking.inventory_hash(self.root),artifacts={'build/matching/test/object.obj':tracking.sha(artifact.read_bytes())},
            functions=[dict(rva=0x1080,state='relocation_match',reason='explicit test evidence')])

    def provide(self):
        with tracking.connect(self.root,True) as conn:
            conn.execute("UPDATE functions SET classification='crt',analysis_stage='analyzed',source_path=NULL WHERE rva=4224")
        fn=tracking.inventory(self.root)[0]
        evidence='docs/library/test_provider.json'
        (self.root/evidence).parent.mkdir(parents=True);(self.root/evidence).write_text('{}')
        provider={k:fn[k] for k in ('rva','symbol_name','byte_size','code_ranges','routine_sha256','routine_hash_format','abi')}
        provider['member_evidence']=evidence
        target,_=tracking.load_target(self.root)
        (self.root/'decomp/runtime_providers.json').write_text(__import__('json').dumps(dict(schema_version=1,
            target_sha256=target['sha256'].lower(),evidence=evidence,functions=[provider],physical_regions=[])))
        self.report['inventory_sha256']=tracking.inventory_hash(self.root)
        self.report['inputs']=input_hashes(self.root)

    def test_only_explicit_external_crt_identities_are_supplied(self):
        self.assertFalse(tracking.supplied_by_runtime(dict(classification='crt',source_path='docs/library/fake.json')))
        self.assertFalse(tracking.supplied_by_runtime(dict(classification='game',runtime_provider='docs/library/fake.json')))
        self.provide();fn=tracking.inventory(self.root)[0]
        self.assertTrue(tracking.supplied_by_runtime(fn));self.assertIsNone(fn['source_path'])
        self.assertEqual(fn['analysis_stage'],'analyzed')

    def test_external_evidence_cannot_hide_changed_game_ranges_or_source_owners(self):
        self.provide()
        with tracking.connect(self.root,True) as conn:conn.execute("UPDATE functions SET classification='game' WHERE rva=4224")
        with self.assertRaises(ValueError):tracking.inventory(self.root)
        with tracking.connect(self.root,True) as conn:
            conn.execute("UPDATE functions SET classification='crt',source_path='decomp/src/game.c' WHERE rva=4224")
        with self.assertRaises(ValueError):tracking.inventory(self.root)
        with tracking.connect(self.root,True) as conn:
            conn.execute("UPDATE functions SET source_path=NULL,abi='wrong' WHERE rva=4224")
        with self.assertRaises(ValueError):tracking.inventory(self.root)

    def test_vendor_removal_preserves_raw_inventory_and_address_evidence(self):
        self.provide();before=tracking.inventory(self.root)
        self.assertEqual([f['rva'] for f in tracking.source_inventory(self.root)],[0x1090])
        data=tracking.snapshot(self.root)
        self.assertEqual([f['rva'] for f in data['functions']],[0x1090]);self.assertEqual(data['summary']['functions'],1)
        self.assertEqual(data['summary']['matching_states'],{'unreviewed':1});self.assertEqual(data['summary']['matched_code_bytes'],0)
        self.assertNotIn('vendor_runtime_matching_functions',data['summary'])
        self.assertEqual(tracking.inventory(self.root),before)

    def test_prior_archive_receipts_stay_historical_without_counting_as_source(self):
        tracking.record_matching(self.report,self.root)
        with tracking.connect(self.root) as conn:before=list(conn.execute('SELECT report_json FROM matching_runs'))[0][0]
        self.provide();self.assertEqual(tracking.snapshot(self.root)['summary']['source_matching_functions'],0)
        with tracking.connect(self.root) as conn:self.assertEqual(list(conn.execute('SELECT report_json FROM matching_runs'))[0][0],before)

    def test_new_vendor_function_results_cannot_be_recorded(self):
        self.provide()
        with self.assertRaises(ValueError):tracking.record_matching(self.report,self.root)

    def test_archive_provenance_cannot_masquerade_as_a_source_result(self):
        report=deepcopy(self.report);report['functions'][0]['producer_kind']='vendor_archive'
        with self.assertRaises(ValueError):tracking.record_matching(report,self.root)

    def test_missing_source_matches_are_never_waived_with_runtime_providers(self):
        with self.assertRaisesRegex(ValueError,'0x1080'):
            enforce(dict(functions=[]),{0x1080,0x2000},runtime_provided={0x2000})
        with self.assertRaisesRegex(ValueError,'0x1080'):
            enforce(dict(functions=[dict(rva=0x1080,state='different')]),{0x1080,0x2000},runtime_provided={0x2000})

    def test_provided_runtime_exclusion_is_explicit_and_limited(self):
        report=dict(functions=[dict(rva=0x1080,state='relocation_match')])
        with self.assertRaisesRegex(ValueError,'0x2000'):enforce(report,{0x1080,0x2000})
        enforce(report,{0x1080,0x2000},runtime_provided={0x2000})

    def test_vendor_rvas_are_rejected_before_any_compiler_or_comparison_runs(self):
        self.provide()
        with self.assertRaisesRegex(ValueError,'compiler-provided'):run(self.root,[0x1080])
        self.assertFalse((self.root/'build/matching/test/comparison.json').exists())

    def test_manually_reconstructed_crt_source_remains_fully_tracked(self):
        with tracking.connect(self.root,True) as conn:conn.execute("UPDATE functions SET classification='crt' WHERE rva=4224")
        self.report['inventory_sha256']=tracking.inventory_hash(self.root)
        tracking.record_matching(self.report,self.root);data=tracking.snapshot(self.root)
        self.assertEqual(data['summary']['functions'],2);self.assertEqual(data['summary']['source_matching_functions'],1)
        self.assertEqual(data['summary']['library_matching_functions'],1)
        self.assertEqual(data['functions'][0]['matching']['state'],'relocation_match')


if __name__=='__main__':unittest.main()
