from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))

from port_inventory import definition_digests, pending_reviews
from port_status import port_progress


class PortPolicyTests(unittest.TestCase):
    def test_previously_matching_cpp_port_needs_behavior_and_can_pass_with_changed_instructions(self):
        baseline = [dict(rva=1, state='relocation_match', owner='old.cpp', form='c')]
        rows = [dict(rva=1, symbol='lookup', owner='port.c', form='c', original_bytes=61)]
        receipt = dict(cpp_migration_rvas=[], inherited_c_rvas=[])
        self.assertEqual(pending_reviews(baseline, rows, set(), {}), [1])
        self.assertEqual(port_progress(rows, {1:'port.c'}, receipt, {})[0]['verified_pure_c'], 0)
        accepted = {1: {'verdict':'accepted'}}
        self.assertEqual(pending_reviews(baseline, rows, set(), accepted), [])
        summary, _ = port_progress(rows, {1:'port.c'}, receipt, accepted)
        self.assertEqual((summary['verified_pure_c'],summary['inherited_pure_c']), (1,0))
        rows[0]['owner'] = 'old.cpp'
        receipt['cpp_migration_rvas'] = [1]
        with self.assertRaisesRegex(ValueError,'pure C'):
            port_progress(rows,{1:'old.cpp'},receipt,accepted)

    def test_definition_identity_preserves_literals_and_token_boundaries(self):
        def digest(body):
            return definition_digests('char *f(int x){'+body+'}')['f']
        self.assertEqual(digest('return "ab";'), digest(' /* old */ return  "ab" ;'))
        self.assertNotEqual(digest('return "ab";'), digest('return "a b";'))
        self.assertNotEqual(digest('x+++x;'), digest('x+ ++x;'))
