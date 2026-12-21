"""The optimized gate must run the full ledger and retain all proof paths."""
import json
import gzip
import hashlib
import io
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

from port_behavior import CONTRACTS, MAX_REPLAY_WORKERS, replay_contracts, replay_costs, sha
from port_check import check_files
from port_dedup import seal, share, snapshot, verify_contents
from port_evidence import read_receipt, replay_bytes, store_replay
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
        for n in (0, -1, MAX_REPLAY_WORKERS + 1):
            with self.assertRaisesRegex(ValueError, 'workers'):
                self.run_gate(n)
        self.rows[1]['contract'] = self.rows[0]['contract']
        with self.assertRaisesRegex(ValueError, 'distinct evidence'):
            self.run_gate()
        self.build.assert_not_called()

    def test_new_and_expensive_first_without_ledger_reordering(self):
        # Prevent the first worker from fetching a second task until both
        # workers have received their assignments.
        ready = Barrier(2, timeout=10)
        seen = []
        def run(root, row, *args, env):
            seen.append(row['rva'])
            if row['rva'] != 0:
                ready.wait()
            return row['rva']
        with patch('port_behavior.replay', side_effect=run):
            result = replay_contracts(ROOT, self.rows, 'production', 'link',
                                      workers=2, costs={0: 30, 1: 9000})
        self.assertEqual(result, [0, 1, 2])
        self.assertEqual(set(seen[:2]), {1, 2})

    def test_prior_proof_is_only_a_scheduling_hint(self):
        data = dict(behavioral_proofs=[dict(rva=1, elapsed_ms=300)])
        with patch('port_behavior.subprocess.check_output', return_value='tree'), \
                patch('port_behavior.find_receipt', return_value='receipt'), \
                patch('port_behavior.read_receipt', return_value=data):
            self.assertEqual(replay_costs(ROOT), {1: 300})
            data['behavioral_proofs'][0]['elapsed_ms'] = None
            self.assertEqual(replay_costs(ROOT), {})


class StorageFormatTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.path = self.root/'result.json'
        self.data = json.dumps({'cases': ['abc'] * 5000}, indent=2).encode() + b'\r\n'
        self.path.write_bytes(self.data)

    def test_gzip_and_legacy_prove_exact_json_and_stored_bytes(self):
        legacy = dict(result='result.json', sha256=sha(self.path))
        self.assertEqual(replay_bytes(self.root, legacy), self.data)
        proof = store_replay(self.root, self.path, self.data)
        self.assertFalse(self.path.exists())
        compressed = self.root/proof['result']
        self.assertEqual(gzip.decompress(compressed.read_bytes()), self.data)
        self.assertEqual(replay_bytes(self.root, proof), self.data)
        for change in [dict(original_bytes=1), dict(original_sha256='0'*64), dict(encoding='other')]:
            with self.assertRaises(ValueError):
                replay_bytes(self.root, dict(proof, **change))
        compressed.write_bytes(gzip.compress(self.data+b' '))
        with self.assertRaisesRegex(ValueError, 'replay evidence'):
            replay_bytes(self.root, proof)
        with self.assertRaisesRegex(ValueError, 'Original'):
            replay_bytes(self.root, dict(proof, sha256=sha(compressed)))

    def test_lossless_check_failure_and_collision_keep_original(self):
        with patch('port_evidence.replay_bytes', return_value=b'wrong'), \
                self.assertRaisesRegex(ValueError, 'Lossless'):
            store_replay(self.root, self.path, self.data)
        self.assertEqual(self.path.read_bytes(), self.data)
        with self.assertRaises(FileExistsError):
            store_replay(self.root, self.path, self.data)
        self.assertEqual(self.path.read_bytes(), self.data)

    def test_large_replay_checks_each_chunk_before_retiring_original(self):
        data = self.data * 64
        self.path.write_bytes(data)
        with patch('port_evidence._stream_verify_gzip',
                   side_effect=lambda *args, on_chunk: on_chunk(b'wrong')), \
                self.assertRaisesRegex(ValueError, 'Lossless'):
            store_replay(self.root, self.path, data)
        self.assertEqual(self.path.read_bytes(), data)

    def test_changed_runner_file_and_link_rejected(self):
        with self.assertRaisesRegex(ValueError, 'changed'):
            store_replay(self.root, self.path, b'not the same')
        os.link(self.path, self.root/'second')
        with self.assertRaisesRegex(ValueError, 'fresh'):
            store_replay(self.root, self.path, self.data)

    def test_hardlink_hash_cache_is_scoped_to_one_snapshot(self):
        os.link(self.path, self.root/'second')
        with patch('port_dedup.hashlib.file_digest', wraps=hashlib.file_digest) as hash_file:
            first = snapshot(self.root)
            self.assertEqual(hash_file.call_count, 1)
            self.path.write_bytes(b'changed')
            self.assertNotEqual(first, snapshot(self.root))
            self.assertEqual(hash_file.call_count, 2)

    def test_reviewed_fixture_budget_is_limited_and_warns(self):
        (self.root/'tests').mkdir()
        fixture = 'tests/runner.py'
        (self.root/fixture).write_bytes(b'a'*9)
        (self.root/'README.md').write_bytes(b'b'*9)
        with patch('port_check.MAX_TOTAL', 10), patch('port_check.MAX_FIXTURES', 10), \
                patch('sys.stderr', new_callable=io.StringIO) as err:
            with self.assertRaisesRegex(ValueError, 'project'):
                check_files(self.root, [fixture,'README.md'], fixtures=set())
            with patch('port_check.records', return_value={1: {'fixtures': {fixture: 'reviewed'}}}):
                self.assertEqual(check_files(self.root, [fixture,'README.md']), 18)
            with patch('port_check.records', side_effect=ValueError('Contract changed')), \
                    self.assertRaisesRegex(ValueError, 'Contract changed'):
                check_files(self.root, [fixture,'README.md'])
            self.assertEqual(check_files(self.root, [fixture,'README.md'], fixtures={fixture}), 18)
            self.assertIn('::warning::reviewed tests', err.getvalue())
            (self.root/fixture).write_bytes(b'a'*11)
            with self.assertRaisesRegex(ValueError, 'reviewed tests'):
                check_files(self.root, [fixture], fixtures={fixture})
            (self.root/fixture).write_bytes(b'MZprivate')
            with self.assertRaisesRegex(ValueError, 'Binary'):
                check_files(self.root, [fixture], fixtures={fixture})

    def test_port_directory_has_dedicated_budget(self):
        cmake = 'port/CMakeLists.txt'
        hdr = 'port/core/include/engine.hpp'
        (self.root/hdr).parent.mkdir(parents=True, exist_ok=True)
        (self.root/cmake).write_bytes(b'a'*5)
        (self.root/hdr).write_bytes(b'b'*4)
        (self.root/'README.md').write_bytes(b'c'*9)
        with patch('port_check.MAX_TOTAL', 10), patch('port_check.MAX_PORT', 10), \
                patch('sys.stderr', new_callable=io.StringIO) as err:
            self.assertEqual(check_files(self.root, [cmake, hdr, 'README.md'], fixtures=set()), 18)
            self.assertIn('::warning::port uses 9 of 10 bytes', err.getvalue())
            (self.root/hdr).write_bytes(b'b'*6)
            with self.assertRaisesRegex(ValueError, 'port'):
                check_files(self.root, [cmake, hdr, 'README.md'], fixtures=set())
            (self.root/hdr).write_bytes(b'\x7fELFbad')
            with self.assertRaisesRegex(ValueError, 'Binary'):
                check_files(self.root, [cmake, hdr], fixtures=set())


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
