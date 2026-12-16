"""Budget boundaries and foreground termination without touching retained proof."""
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import workspace_storage as storage


class WorkspaceStorageTests(unittest.TestCase):
    @unittest.skipUnless(sys.platform == 'linux' and shutil.which('c++'), 'Linux host compiler')
    def test_full_scanner_matches_du_and_rejects_corruption(self):
        with tempfile.TemporaryDirectory() as tmp, patch.dict(os.environ, RACING_BUILD_SCRATCH=tmp):
            root = Path(tmp)/'project'
            scratch = Path(tmp)/'scratch'
            retained = Path(tmp)/'retained data'
            for folder in (root, scratch, retained):
                folder.mkdir()
            (root/storage.RETAINED_ROOTS_FILE).write_text(json.dumps({'roots': [str(retained)]}))
            self.assertEqual(storage.scanner_command(root)[0], 'du')
            scanner, = storage.install_scanner(root)
            self.assertEqual(storage.install_scanner(root), [scanner])
            for i in range(60):
                folder = root/str(i)/'nested'
                folder.mkdir(parents=True)
                name = folder/'data'
                name.write_bytes(os.urandom(8193))
                os.link(name, scratch/str(i))
                os.link(name, retained/str(i))
                (folder/'link').symlink_to(root)
            (retained/'broken').symlink_to(retained/'missing')
            (scratch/'unshared').write_bytes(b'x' * 65536)
            paths = [root, scratch, retained]
            for _ in range(3):
                expected = subprocess.check_output(['du','-s','-B1','--',*paths])
                self.assertEqual(subprocess.check_output([scanner,*paths]), expected)
                self.assertEqual(storage.measure(root, scratch)['allocated_bytes'],
                                 sum(int(line.split(b'\t')[0]) for line in expected.splitlines()))
                (scratch/'unshared').write_bytes(os.urandom(200000))
            with self.assertRaises(subprocess.CalledProcessError):
                subprocess.run([scanner,root,root/'missing'], capture_output=True, check=True)
            Path(scanner).write_bytes(b'changed')
            with self.assertRaisesRegex(ValueError, 'digest mismatch'):
                storage.measure(root, scratch)

    def test_timeout_does_not_admit_a_partial_measurement(self):
        with patch.object(subprocess, 'run', side_effect=subprocess.TimeoutExpired('du', 60)):
            with self.assertRaises(subprocess.TimeoutExpired):
                storage.check_storage(Path('/project'))

    def test_admission_boundary_reserves_five_decimal_gigabytes(self):
        limit = storage.LIMIT_BYTES - storage.HEADROOM_BYTES
        self.assertEqual(limit, 295_000_000_000)
        for used in (limit, storage.LIMIT_BYTES, storage.LIMIT_BYTES + 1):
            with self.subTest(used=used), patch.object(storage, 'measure', return_value={'allocated_bytes': used}):
                with self.assertRaises(storage.StorageLimitError):
                    storage.check_storage(Path('.'))
        with patch.object(storage, 'measure', return_value={'allocated_bytes': limit - 1}):
            self.assertEqual(storage.check_storage(Path('.'))['allocated_bytes'], limit - 1)

    def test_workspace_and_external_scratch_counted_without_double_counting(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / 'project'; root.mkdir()
            scratch = Path(tmp) / 'scratch'; scratch.mkdir()
            (root / 'retained-proof').write_bytes(b'evidence' * 1000)
            (scratch / 'input').write_bytes(b'input' * 1000)
            report = storage.measure(root, scratch)
            self.assertEqual(len(report['roots']), 2)
            self.assertEqual(report['allocated_bytes'], sum(report['roots'].values()))
            self.assertFalse(report['kernel_quota_enforced'])
            self.assertEqual(len(storage.measure(root, root)['roots']), 1)

    def test_missing_root_and_incomplete_measurement_fail_closed(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(subprocess.CalledProcessError):
                storage.measure(Path(tmp) / 'missing')
            with patch.object(subprocess, 'run', return_value=subprocess.CompletedProcess([], 0, '', '')):
                with self.assertRaisesRegex(ValueError, 'Incomplete'):
                    storage.measure(Path(tmp))

    def test_retained_external_roots_and_shared_inodes_count_once(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / 'project'; root.mkdir()
            scratch = Path(tmp) / 'scratch'; scratch.mkdir()
            retained = Path(tmp) / 'retained'; retained.mkdir()
            child = retained / 'child'; child.mkdir()
            proof = root / 'proof'; proof.write_bytes(b'p' * 65536)
            os.link(proof, retained / 'same-proof')
            (retained / 'additional-proof').write_bytes(b'e' * 131072)
            before = storage.measure(root, scratch)['allocated_bytes']
            (root / storage.RETAINED_ROOTS_FILE).write_text(json.dumps(
                {'roots': [str(child), str(retained), str(retained)]}))
            report = storage.measure(root, scratch)
            self.assertEqual(set(report['roots']), {str(root), str(scratch), str(retained)})
            self.assertGreaterEqual(report['allocated_bytes'] - before, 131072)
            raw = subprocess.check_output(['du', '-s', '-B1', '--', str(root), str(scratch), str(retained)], text=True)
            self.assertEqual(report['allocated_bytes'], sum(int(line.split('\t')[0]) for line in raw.splitlines()))

    def test_invalid_or_missing_retained_root_fails_closed(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp) / 'project'; root.mkdir()
            config = root / storage.RETAINED_ROOTS_FILE
            for settings in ({'roots': 'wrong'}, {'roots': [1]}, {'roots': ['relative']},
                             {'roots': [str(Path(tmp) / 'missing')]}, {'roots': [tmp]}):
                with self.subTest(settings=settings):
                    config.write_text(json.dumps(settings))
                    with self.assertRaises((ValueError, OSError)):
                        storage.measure(root)

    def test_nonfile_retained_inventory_does_not_silently_disable_accounting(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            config = root / storage.RETAINED_ROOTS_FILE
            config.mkdir()
            with self.assertRaisesRegex(ValueError, 'must be a file'):
                storage.measure(root)
            config.rmdir()
            config.symlink_to(root / 'missing-inventory')
            with self.assertRaisesRegex(ValueError, 'must be a file'):
                storage.measure(root)

    def test_transient_scan_failure_retries_complete_measurement(self):
        root = Path('/project')
        failed = subprocess.CalledProcessError(1, ['du'], '123\t/project\n')
        good = subprocess.CompletedProcess([], 0, '456\t/project\n', '')
        with patch.object(subprocess, 'run', side_effect=[failed, good]) as run:
            self.assertEqual(storage.measure(root)['allocated_bytes'], 456)
            self.assertEqual(run.call_count, 2)

    @unittest.skipUnless(os.name == 'posix', 'Workspace launcher is a POSIX host tool')
    def test_budget_or_measurement_failure_stops_own_command_and_preserves_evidence(self):
        for error in (storage.StorageLimitError('budget exceeded'), OSError('cannot measure')):
            with self.subTest(error=error), tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp); evidence = root / 'proof'; evidence.write_text('retain')
                marker = root / 'should-not-exist'
                command = [sys.executable, '-c', 'import time,pathlib,sys; time.sleep(3); pathlib.Path(sys.argv[1]).write_text("bad")', str(marker)]
                with patch.object(storage, 'MONITOR_SECONDS', 0.01), \
                        patch.object(storage, 'check_storage', side_effect=error), \
                        patch('sys.stderr', new_callable=io.StringIO):
                    self.assertEqual(storage.run_guarded(command, os.environ.copy(), root, root), 75)
                self.assertFalse(marker.exists())
                self.assertEqual(evidence.read_text(), 'retain')

    @unittest.skipUnless(os.name == 'posix', 'Workspace launcher is a POSIX host tool')
    def test_normal_exit_status_preserved(self):
        self.assertEqual(storage.run_guarded([sys.executable, '-c', 'raise SystemExit(7)'],
                                             os.environ.copy(), Path('.'), None), 7)


if __name__ == '__main__':
    unittest.main()
