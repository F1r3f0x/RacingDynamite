"""A measured code change and an authored hypothesis verdict answer different questions."""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from experiment_verdict import specific_hypothesis
from windows_tracking import sha


class SpecificVerdictTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.name = 'build/signed-switch/review.json'
        self.candidate = dict(ref='refs/candidates/signed-switch', tree='b' * 40)
        self.parent = dict(ref='refs/candidates/unchanged-owner', tree='a' * 40)
        self.report = dict(root_rva=0x122d0, candidate_snapshot=self.candidate, experiment_valid=True,
                           prediction=dict(met=True, specific_prediction_confirmed=None),
                           parent_comparison=dict(snapshot=self.parent))
        self.review_sha = self.put(self.name, self.report)
        self.causal = 'build/signed-switch/causal-review.json'
        self.outcome = 'build/signed-switch/outcome.json'
        self.blocker = 'build/window-proc-recovery/blocker.json'

    def put(self, name, value):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        payload = json.dumps(value).encode()
        path.write_bytes(payload)
        return sha(payload)

    def verdict(self):
        return specific_hypothesis(self.root, self.name, self.review_sha, self.report,
                                   'Reject signed classification if native JA becomes JG.')

    def signed_switch(self):
        # Shapes and measured branch change from the 0x122D0 retained trial.
        causal_sha = self.put(self.causal, dict(parent=self.parent, candidate=self.candidate,
                                                changed_bytes=[dict(offset=12, before=119, after=127)]))
        outcome_sha = self.put(self.outcome, dict(outcome='Rejected: only JA->JG at +12; native uses JA.',
                                                  production_matches_preserved=17))
        pins = {self.causal: causal_sha, self.outcome: outcome_sha}
        pins[self.blocker] = self.put(self.blocker, dict(rva=0x122d0, evidence=pins))
        return pins

    def test_signed_switch_records_the_authored_rejection_and_all_bindings(self):
        pins = self.signed_switch()
        result = self.verdict()
        self.assertTrue(self.report['prediction']['met'])
        self.assertEqual(result['status'], 'rejected')
        self.assertIn('JA->JG at +12', result['observation'])
        self.assertEqual(result['candidate_snapshot'], self.candidate)
        self.assertEqual(result['evidence'], {self.name: self.review_sha, **pins})

    def test_unbound_split_outcome_stays_pending_and_changed_evidence_fails(self):
        self.signed_switch()
        self.put(self.outcome, dict(outcome='Confirmed: forged finding'))
        with self.assertRaisesRegex(ValueError, 'Changed hypothesis evidence'):
            self.verdict()
        (self.root / self.blocker).unlink()
        self.assertEqual(self.verdict()['status'], 'pending')

    def test_snapshot_or_review_digest_mismatch_fails(self):
        for binding in (dict(candidate_snapshot=self.parent),
                        dict(candidate=self.candidate, parent=self.candidate),
                        dict(review_sha256='0' * 64)):
            with self.subTest(binding=binding):
                self.put(self.causal, dict(**binding, specific_prediction_confirmed=True))
                with self.assertRaisesRegex(ValueError, 'differ'):
                    self.verdict()

    def test_boolean_partial_and_freeform_verdicts_keep_the_observation(self):
        for record, status, observation in [
            (dict(specific_prediction_confirmed=False, observation='No change'), 'rejected', 'No change'),
            (dict(specific_prediction_confirmed=True, causal_result='Store order recovered'), 'confirmed', 'Store order recovered'),
            (dict(specific_prediction_confirmed='Partial: frame recovered'), 'partial', 'Partial: frame recovered'),
            (dict(outcome='The frame still differs.'), 'reviewed', 'The frame still differs.'),
        ]:
            self.put(self.causal, dict(**record, review_sha256=self.review_sha))
            result = self.verdict()
            self.assertEqual((result['status'], result['observation']), (status, observation))

    def test_missing_review_and_unmeasured_prediction(self):
        self.assertEqual(self.verdict()['status'], 'pending')
        self.put(self.causal, dict(candidate=self.candidate, specific_prediction_confirmed=True))
        self.assertEqual(self.verdict()['status'], 'pending')  # Parent is unbound.
        self.report['prediction']['met'] = None
        self.assertEqual(self.verdict()['status'], 'unmeasured')

    def test_custom_review_name_requires_its_own_digest(self):
        self.name = 'build/signed-switch/second-review.json'
        self.put(self.causal, dict(candidate=self.candidate, parent=self.parent, outcome='Rejected: earlier trial'))
        self.assertEqual(self.verdict()['status'], 'pending')
        self.put(self.causal, dict(review_sha256=self.review_sha, outcome='Partial: recovered return only'))
        self.assertEqual(self.verdict()['status'], 'partial')

    def test_reviewer_evidence_hash_checked(self):
        pin = self.put('build/instructions.json', {'offset': 12})
        self.put(self.causal, dict(review_sha256=self.review_sha, specific_prediction_confirmed=False,
                                  evidence={'build/instructions.json': pin}))
        self.assertEqual(self.verdict()['evidence']['build/instructions.json'], pin)
        self.put('build/instructions.json', {'offset': 13})
        with self.assertRaisesRegex(ValueError, 'Changed hypothesis review evidence'):
            self.verdict()
