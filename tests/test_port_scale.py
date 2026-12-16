"""Regression tests for bounded memory hashing, proof paths and review batches."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
from memory_digest import memory_digest
from port_batch import changed_records, check_members, groups, review_batch
from port_behavior import CONTRACTS, verify_behavioral_proofs
from port_evidence import proof_layout, proof_parent, read_receipt


class DigestTests(unittest.TestCase):
    def test_all_bytes_in_order_across_boundaries(self):
        data = bytearray(range(256)) * 2048
        base = 0x1003
        engine = Mock()
        engine.mem_read.side_effect = lambda a, n: data[a-base:a-base+n]
        for size in (0, 1, 131071, 131072, 131073, len(data)-7, len(data)):
            engine.reset_mock()
            self.assertEqual(memory_digest(engine, base, size), hashlib.sha256(data[:size]).hexdigest())
            next_address = base
            for call in engine.mem_read.call_args_list:
                start, n = call.args
                self.assertEqual(start, next_address)
                self.assertTrue(0 < n <= 131072)
                next_address += n
            self.assertEqual(next_address, base + size)
        before = memory_digest(engine, base, len(data))
        data[-1] ^= 1
        self.assertNotEqual(memory_digest(engine, base, len(data)), before)

    def test_read_errors_are_fatal(self):
        engine = Mock()
        engine.mem_read.side_effect = [bytearray(131072), bytearray()]
        with self.assertRaisesRegex(ValueError, 'Short'):
            memory_digest(engine, 3, 131073)
        engine.mem_read.side_effect = RuntimeError('fault')
        with self.assertRaisesRegex(RuntimeError, 'fault'):
            memory_digest(engine, 3, 100)
        with self.assertRaises(ValueError):
            memory_digest(engine, 3, -1)


class BatchTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.rows = {i: dict(rva=i, owner='menu.c', contract=name,
                             review=dict(commit='source', result=f'{i}/result.json',
                                         result_sha256=str(i), cases_sha256='cases'))
                     for i, name in enumerate(list(CONTRACTS)[:3], 1)}

    def test_planner_keeps_all_targets_and_groups_only_same_owner(self):
        candidates = [dict(owner=owner, rva=i) for i, owner in enumerate('abaca')]
        batches = groups(candidates, 2)
        self.assertEqual([[r['rva'] for r in b] for b in batches], [[0, 2], [4], [1], [3]])
        with self.assertRaises(ValueError):
            groups(candidates, 1)

    def test_exact_diff_and_independent_evidence(self):
        paths = b'tracking/behavior/0x1.json\0tracking/behavior/0x3.json\0'
        with patch('port_batch.subprocess.check_output', return_value=paths) as diff:
            rows = changed_records(self.root, 'tree', self.rows)
            self.assertEqual(rows, [self.rows[1], self.rows[3]])
            diff.assert_called_once()
            diff.side_effect = subprocess.CalledProcessError(1, 'git')
            with self.assertRaises(subprocess.CalledProcessError):
                changed_records(self.root, 'tree', self.rows)
        with patch('port_batch.verify_review') as verify:
            check_members(rows, '0x3,0x1')
            batch = review_batch(self.root, rows, 'original')
            self.assertEqual([c.args[1] for c in verify.call_args_list], rows)
            self.assertEqual([r['rva'] for r in batch], [1, 3])
            verify.side_effect = [None, ValueError('invalid second mutation')]
            with self.assertRaisesRegex(ValueError, 'second mutation'):
                review_batch(self.root, rows, 'original')
        (self.root/'build').mkdir()
        path = self.root/'build/review-batch.json'
        path.write_text(json.dumps(batch))
        receipt = dict(review_batch=[1, 3], proof=str(self.root), tree='a')
        batch.pop()
        path.write_text(json.dumps(batch))
        with self.assertRaisesRegex(ValueError, 'batch'):
            verify_behavioral_proofs(receipt, self.rows)

    def test_wrong_members_and_reused_reports_fail(self):
        rows = list(self.rows.values())
        for expected in ('1', '1,2', '1,2,2', '1,2,4', '1,2,3,4', ''):
            with self.subTest(expected=expected), self.assertRaises(ValueError):
                check_members(rows, expected)
        rows[1]['review']['result'] = rows[0]['review']['result']
        with patch('port_batch.verify_review'), self.assertRaisesRegex(ValueError, 'distinct'):
            review_batch(self.root, rows, 'original')


class ProofPathTests(unittest.TestCase):
    def test_short_and_long_roots_keep_full_tree_and_unique_runs(self):
        self.assertEqual(proof_layout(Path('/'+'a'*66)), 'standard')
        long = Path('/'+'a'*71)
        self.assertEqual(proof_layout(long), 'compact')
        tree = 'a'*40
        parent = proof_parent(long, tree, 'compact')
        longest = (parent/'run-12345678/build/raster-span-a-ordinary-core-contract'/
                   ('1'*32)/'candidate/race_collision_coordinator.obj')
        self.assertLessEqual(len(bytes(longest)), 256)
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root/'build/port-receipts'/(tree+'.json')
            path.parent.mkdir(parents=True)
            for layout in ('standard', 'compact'):
                receipt = dict(port_policy='behavior-v1', tree=tree, proof_layout=layout,
                               proof='/moved/run-a', production_link='/moved/run-a/link.json')
                path.write_text(json.dumps(receipt))
                self.assertEqual(Path(read_receipt(path)['proof']), proof_parent(root, tree, layout)/'run-a')
            with self.assertRaises(ValueError):
                proof_parent(root, tree, '../escape')
