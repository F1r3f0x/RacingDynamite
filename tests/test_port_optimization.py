"""The optimized gate must run the full ledger and retain all proof paths."""
import json
import os
from pathlib import Path
import shutil
import sys
import tempfile
from threading import Barrier, Event
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))

from port_behavior import CONTRACTS, replay_contracts, sha
from port_dedup import seal, share, snapshot, verify_contents
from port_evidence import read_receipt
from port_private import publish


class ParallelTests(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.work = Path(work.name)
        self.enterContext(patch.dict(os.environ, RACING_BUILD_SCRATCH=work.name))
        self.rows = {i: dict(contract=name, owner='a.c', rva=i)
                     for i, name in enumerate(list(CONTRACTS)[:3])}
        self.build = self.enterContext(patch('port_behavior.build_contract_owner', return_value='fresh'))

    def run_gate(self, workers=2):
        return replay_contracts(ROOT, self.rows, 'production', 'link', workers=workers)

    def test_parallel_isolation_order_and_one_fresh_owner(self):
        ready = Barrier(2, timeout=10)
        finished = Event()
        seen = {}

        def run(root, row, production, link, owner, *, env):
            self.assertEqual((production, link, owner), ('production', 'link', 'fresh'))
            self.assertEqual(env['WINEPREFIX'], env['IGNITION_MATCH_WINEPREFIX'])
            self.assertEqual(Path(env['WINEPREFIX']).parent, Path(env['TMPDIR']))
            self.assertEqual(env['RACING_BUILD_SCRATCH'], env['TMPDIR'])
            i = row['rva']
            seen[i] = env['WINEPREFIX']
            if i < 2:
                ready.wait()
            if i == 0:
                self.assertTrue(finished.wait(10))
            else:
                finished.set()
            return i

        with patch('port_behavior.replay', side_effect=run) as replay:
            self.assertEqual(self.run_gate(), [0, 1, 2])
        self.assertEqual(replay.call_count, 3)
        self.build.assert_called_once_with(ROOT, 'a.c')
        self.assertNotEqual(seen[0], seen[1])
        self.assertEqual(list(self.work.iterdir()), [])

    def test_worker_failure_aborts_and_joins(self):
        ready = Barrier(2, timeout=10)
        finished = Event()

        def run(root, row, *args, env):
            if row['rva'] < 2:
                ready.wait()
            if row['rva'] == 1:
                raise ValueError('mutation escaped')
            finished.set()
            return row['rva']

        with patch('port_behavior.replay', side_effect=run), self.assertRaisesRegex(ValueError, 'mutation'):
            self.run_gate()
        self.assertTrue(finished.is_set())
        self.assertEqual(list(self.work.iterdir()), [])

    def test_invalid_limits_and_result_collisions_fail_before_build(self):
        for n in (0, -1, 9):
            with self.assertRaisesRegex(ValueError, 'workers'):
                self.run_gate(n)
        self.rows[1]['contract'] = self.rows[0]['contract']
        with self.assertRaisesRegex(ValueError, 'distinct evidence'):
            self.run_gate()
        self.build.assert_not_called()


class RetentionTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)/'proof'
        vendor = self.root/'production'
        vendor.mkdir(parents=True)
        self.original = vendor/'shared.obj'
        self.original.write_bytes(b'production')
        link = self.root/'link.json'
        link.write_text(json.dumps(dict(image=str(vendor/'game.exe'),
                                        artifact_hashes={str(self.original):sha(self.original)})))
        self.receipt = dict(proof=str(self.root), production_link=str(link),
                            behavioral_proofs=[dict(result='test/result.json')])
        self.a, self.b = [self.root/'test'/name for name in ('candidate', 'negative')]
        for directory in (self.a, self.b):
            directory.mkdir(parents=True)
            shutil.copyfile(self.original, directory/'shared.obj')
            (directory/'driver.obj').write_bytes(b'production')
            (directory/'run.log').write_bytes(b'production')

    def test_round_trip_and_independent_production_copy(self):
        before = snapshot(self.root)
        self.receipt['proof_contents'] = seal(self.receipt)
        self.assertEqual(self.receipt['proof_contents']['shared_copies'], 1)
        verify_contents(self.receipt)
        self.assertEqual(snapshot(self.root), before)
        shared = self.a/'shared.obj'
        self.assertTrue(shared.samefile(self.b/'shared.obj'))
        self.assertFalse(shared.samefile(self.original))
        self.assertFalse(shared.stat().st_mode & 0o222)
        for name in ('driver.obj', 'run.log'):
            self.assertFalse((self.a/name).samefile(self.b/name))
        unpacked = self.root.parent/'expanded'
        shutil.copytree(self.root, unpacked)
        self.assertEqual(snapshot(unpacked), before)
        self.assertEqual((unpacked/'test/candidate/shared.obj').stat().st_nlink, 1)
        shared.chmod(0o600)
        shared.write_bytes(b'corrupt')
        self.assertEqual(self.original.read_bytes(), b'production')
        with self.assertRaisesRegex(ValueError, 'contents changed'):
            verify_contents(self.receipt)

    def test_repeat_qualification_preserves_previous_receipt_and_dashboard(self):
        receipts = self.root/'build/port-receipts'
        dashboard = self.root/'dashboard.html'
        for run in ('old', 'new'):
            proof = self.root/'build/port-proofs/abc'/('run-' + run)
            receipt = dict(tree='abc', proof=str(proof), production_link=str(proof/'link.json'),
                           port_policy='behavior-v1')
            dashboard.write_text(run)
            publish(receipts, 'abc', receipt, dashboard)
        old, = (receipts/'history').glob('*/abc.json')
        for name, path in [('old', old), ('new', receipts/'abc.json')]:
            self.assertEqual(Path(read_receipt(path)['proof']).name, 'run-' + name)
            self.assertEqual(path.with_suffix('.html').read_text(), name)

    def test_mutation_with_same_basename_is_not_shared(self):
        (self.b/'shared.obj').write_bytes(b'mutation')
        before = snapshot(self.root)
        self.assertEqual(seal(self.receipt)['shared_copies'], 0)
        self.assertEqual(snapshot(self.root), before)

    def test_missing_unreferenced_log_fails_verification(self):
        self.receipt['proof_contents'] = seal(self.receipt)
        (self.b/'run.log').unlink()
        with self.assertRaisesRegex(ValueError, 'paths'):
            verify_contents(self.receipt)

    def test_unexpected_links_rejected_before_modification(self):
        outside = self.root.parent/'outside'
        outside.write_bytes(b'production')
        symlink = self.a/'alias'
        symlink.symlink_to(outside)
        with self.assertRaisesRegex(ValueError, 'Unexpected proof entry'):
            seal(self.receipt)
        symlink.unlink()
        os.link(self.b/'shared.obj', self.root.parent/'other')
        with self.assertRaisesRegex(ValueError, 'independent'):
            seal(self.receipt)
        self.assertEqual((self.a/'shared.obj').stat().st_nlink, 1)

    def test_failed_atomic_replacement_keeps_both_inputs(self):
        before = snapshot(self.root)
        with patch.object(Path, 'replace', side_effect=OSError('no space')), self.assertRaises(OSError):
            seal(self.receipt)
        self.assertEqual(snapshot(self.root), before)
        (self.b/'shared.obj').write_bytes(b'changed')
        before = snapshot(self.root)
        with self.assertRaisesRegex(ValueError, 'changed before'):
            share(self.a/'shared.obj', self.b/'shared.obj')
        self.assertEqual(snapshot(self.root), before)
