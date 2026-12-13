"""Budget boundaries and foreground termination without touching retained proof."""
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import workspace_storage as storage


class WorkspaceStorageTests(unittest.TestCase):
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
