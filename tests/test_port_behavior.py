import copy
import hashlib
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
from port_behavior import check_result, pending_ports, records, require_promotion, sha
from port_records import encode


class BehavioralGateTests(unittest.TestCase):
    def setUp(self):
        record = records(ROOT)[0x4bb90]
        self.record = copy.deepcopy(record)
        passed = dict(final_equal=True, ordered_writes_equal=True)
        cases = [dict(case='example', comparisons=dict(candidate=passed, negative=dict(final_equal=False)))]
        self.record['review'].update(cases=1, mutation_detections=1,
                                     cases_sha256=hashlib.sha256(encode(cases).encode()).hexdigest())
        row = dict(rva=record['rva'], symbol=record['symbol'], implementation=dict(form='c'))
        self.evidence = dict(target='original', sources=dict(candidate='owner', negative='mutation'),
                             production_link_sha256='production', candidate_comparison=dict(root=row),
                             native=dict(candidate=dict(exit_code=0), negative=dict(exit_code=42)), cases=cases)

    def check(self):
        check_result(self.record, self.evidence, 'original', 'owner', 'production')

    def test_positive_and_stale_link(self):
        self.check()
        self.evidence['production_link_sha256'] = 'old'
        with self.assertRaisesRegex(ValueError, 'inputs'):
            self.check()

    def test_ordered_write_failure(self):
        self.evidence['cases'][0]['comparisons']['candidate']['ordered_writes_equal'] = False
        with self.assertRaisesRegex(ValueError, 'Differential'):
            self.check()

    def test_wrong_depth_must_fail(self):
        self.evidence['cases'][0]['comparisons']['negative']['final_equal'] = True
        with self.assertRaisesRegex(ValueError, 'Differential'):
            self.check()

    def test_native_control_must_reach_expected_failure(self):
        self.evidence['native']['negative']['exit_code'] = 1
        with self.assertRaisesRegex(ValueError, 'Native'):
            self.check()

    def test_smaller_contract_and_stale_owner(self):
        self.evidence['cases'].clear()
        with self.assertRaisesRegex(ValueError, 'Differential'):
            self.check()
        self.evidence['sources']['candidate'] = 'other'
        with self.assertRaisesRegex(ValueError, 'inputs'):
            self.check()

    def test_pending_conversion_and_stale_receipt(self):
        baseline = [dict(rva=1, form='hybrid'), dict(rva=2, form='c')]
        rows = [dict(rva=i, implementation=dict(form='c'), state='different') for i in (1, 2)]
        self.assertEqual(pending_ports(baseline, rows, {}), [1])
        self.assertEqual(pending_ports(baseline, rows, {1}), [])
        receipt = dict(tree='tree', pending_behavioral_rvas=[1], behavioral_acceptances=0, behavioral_proofs=[])
        with self.assertRaises(ValueError):
            require_promotion(receipt, 'tree', {})
        receipt['pending_behavioral_rvas'] = []
        with self.assertRaises(ValueError):
            require_promotion(receipt, 'another tree', {})
        with self.assertRaises(ValueError):
            require_promotion(receipt, 'tree', {1})

    def test_promotion_rechecks_link_and_replay_files(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            link = root/'link.json'
            link.write_text('{}')
            result = root/'result.json'
            result.write_text(json.dumps(dict(production_link_sha256=sha(link))))
            proof = dict(rva=1, result=result.name, sha256=sha(result))
            receipt = dict(tree='tree', proof=str(root), production_link=str(link),
                           pending_behavioral_rvas=[], behavioral_acceptances=1, behavioral_proofs=[proof])
            require_promotion(receipt, 'tree', {1})
            link.write_text('changed')
            with self.assertRaisesRegex(ValueError, 'link evidence'):
                require_promotion(receipt, 'tree', {1})
            result.write_text('{}')
            with self.assertRaisesRegex(ValueError, 'replay evidence'):
                require_promotion(receipt, 'tree', {1})
