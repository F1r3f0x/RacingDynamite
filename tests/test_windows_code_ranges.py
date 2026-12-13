"""Disjoint Windows provenance, immutable imports and lossless schema upgrade."""
import contextlib
import io
import json
from pathlib import Path
import sqlite3
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import db
import windows_tracking as tracking
from windows_code_ranges import attach_ranges, fingerprint, validate_ranges, RANGE_HASH
from matching_fixture import fixture


class RangeTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.data = fixture(self.root)
        tracking.migrate(self.root)
        _, self.sections = tracking.pe_inventory(self.data)
        for name, value in [('ROOT', self.root), ('load_target', lambda: tracking.load_target(self.root)),
                            ('connect', lambda writable=False: tracking.connect(self.root, writable))]:
            patcher = patch.object(db, name, value)
            patcher.start()
            self.addCleanup(patcher.stop)
        self.ranges = [dict(rva=0x10a0, byte_size=4), dict(rva=0x10b0, byte_size=4)]

    def invoke(self, command, rva='0x10a0', *args):
        with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            return db.main([command, rva, *args, '--evidence', 'docs/ghidra/evidence.md',
                            '--confidence', 'independent range fixture'])

    def imported(self):
        self.assertEqual(self.invoke('add-candidate', '0x10a0', '--code-range', '0x10a0:4',
                                     '--code-range', '0x10b0:4'), 0)
        return next(f for f in tracking.snapshot(self.root)['functions'] if f['rva'] == 0x10a0)

    def test_import_hashes_only_owned_bytes_and_exports_ranges(self):
        fn = self.imported()
        self.assertEqual(fn['byte_size'], 8)
        self.assertEqual(fn['code_ranges'], self.ranges)
        self.assertEqual(fn['routine_hash_format'], RANGE_HASH)
        self.assertEqual(fn['analysis_stage'], 'unidentified')
        self.assertEqual(fn['routine_sha256'], fingerprint(self.data, self.sections, 0x10a0, self.ranges, True))
        self.assertNotEqual(fn['routine_sha256'], tracking.sha(bytes(8)))
        snap = tracking.audit(self.root)
        self.assertEqual(snap['summary']['recorded_extent_bytes'], 24)
        self.assertEqual(snap['summary']['summed_extent_bytes'], 24)
        self.assertEqual(snap['summary']['reconstructed_extent_bytes'], 8)
        tracking.export(self.root)
        tracking.export(self.root, check=True)
        dump_path = self.root / 'database/dump.sql'
        self.assertFalse(dump_path.exists())
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(db.main(['dump-sql']), 0)
        dump = dump_path.read_text(encoding='utf-8')
        tracking.export(self.root, check=True)
        self.assertEqual(dump_path.read_text(encoding='utf-8'), dump)
        payload = json.loads((self.root / 'docs/tracking/windows_inventory.json').read_text(encoding='utf-8'))
        self.assertEqual(payload['schema_version'], 4)
        self.assertIn('Code ranges', (self.root / 'docs/ghidra/functions.md').read_text(encoding='utf-8'))
        self.assertIn('0x10A0+4', (self.root / 'docs/ghidra/functions.md').read_text(encoding='utf-8'))
        with contextlib.closing(sqlite3.connect(':memory:')) as restored, restored:
            restored.execute('PRAGMA foreign_keys=ON')
            restored.executescript(dump)
            self.assertEqual(restored.execute('SELECT count(*) FROM function_ranges').fetchone()[0], 2)
            self.assertEqual(restored.execute('PRAGMA foreign_key_check').fetchall(), [])
            self.assertEqual(restored.execute('PRAGMA foreign_keys').fetchone()[0], 1)

    def test_range_fingerprint_binds_locations_sizes_and_entry_but_excludes_holes(self):
        first = fingerprint(self.data, self.sections, 0x10a0, self.ranges, True)
        changed = bytearray(self.data)
        changed[0x10a8 - 0x1000 + 512] = 0xff
        self.assertEqual(first, fingerprint(changed, self.sections, 0x10a0, self.ranges, True))
        changed[0x10a0 - 0x1000 + 512] = 0xff
        self.assertNotEqual(first, fingerprint(changed, self.sections, 0x10a0, self.ranges, True))
        self.assertNotEqual(first, fingerprint(self.data, self.sections, 0x10b0, self.ranges, True))
        other = [self.ranges[0], dict(rva=0x10b4, byte_size=4)]
        self.assertNotEqual(first, fingerprint(self.data, self.sections, 0x10a0, other, True))
        split = [dict(rva=0x10a0, byte_size=2), dict(rva=0x10a2, byte_size=2), self.ranges[1]]
        self.assertNotEqual(first, fingerprint(self.data, self.sections, 0x10a0, split, True))

    def test_version_one_manifest_has_a_stable_independent_vector(self):
        self.assertEqual(fingerprint(self.data, self.sections, 0x10a0, self.ranges, True),
                         'd57c2614e47d4d0471018e0daaf324e11d18ea144fd33176811e4d3c9a23062d')

    def test_entry_can_follow_an_earlier_shared_tail(self):
        self.assertEqual(self.invoke('add-candidate', '0x10b0', '--code-range', '0x10a0:4',
                                     '--code-range', '0x10b0:4'), 0)
        tracking.audit(self.root)

    def test_invalid_ranges_and_duplicate_import_leave_database_unchanged(self):
        before = (self.root / 'database/decomp.db').read_bytes()
        for args in [('--code-range', '0x10a0:0'), ('--code-range', '0x10b0:4'),
                     ('--code-range', '0x10b0:4', '--code-range', '0x10a0:4'),
                     ('--code-range', '0x10a0:8', '--code-range', '0x10a4:4'),
                     ('--code-range', '0x10a0:4', '--code-range', '0x11ff:4')]:
            self.assertEqual(self.invoke('add-candidate', '0x10a0', *args), 1)
            self.assertEqual((self.root / 'database/decomp.db').read_bytes(), before)
        self.imported()
        before = (self.root / 'database/decomp.db').read_bytes()
        self.assertEqual(self.invoke('add-candidate', '0x10a0', '--code-range', '0x10a0:4'), 1)
        self.assertEqual((self.root / 'database/decomp.db').read_bytes(), before)

    def test_nonexecutable_opt_in_is_required_for_every_range(self):
        sections = [dict(self.sections[0], executable=False)]
        with patch.object(db, 'pe_inventory', return_value=([], sections)):
            self.assertEqual(self.invoke('add-candidate', '0x10a0', '--code-range', '0x10a0:4'), 1)
            self.assertEqual(self.invoke('add-candidate', '0x10a0', '--code-range', '0x10a0:4',
                                         '--allow-nonexecutable'), 0)
        tracking.audit(self.root)

    def test_describe_unknown_extent_preserves_stage_and_then_refuses_replacement(self):
        self.assertEqual(self.invoke('add-candidate'), 0)
        self.assertEqual(self.invoke('describe', '0x10a0', '--code-range', '0x10a0:4',
                                     '--code-range', '0x10b0:4'), 0)
        fn = next(f for f in tracking.snapshot(self.root)['functions'] if f['rva'] == 0x10a0)
        self.assertEqual(fn['analysis_stage'], 'unidentified')
        self.assertEqual(fn['routine_hash_format'], RANGE_HASH)
        before = (self.root / 'database/decomp.db').read_bytes()
        self.assertEqual(self.invoke('describe', '0x10a0', '--code-range', '0x10a0:4',
                                     '--code-range', '0x10b4:4'), 1)
        self.assertEqual((self.root / 'database/decomp.db').read_bytes(), before)

    def test_legacy_extent_restatement_does_not_change_its_fingerprint(self):
        before = tracking.snapshot(self.root)['functions'][0]['routine_sha256']
        self.assertEqual(self.invoke('describe', '0x1080', '--code-range', '0x1080:8'), 0)
        after = tracking.snapshot(self.root)['functions'][0]
        self.assertEqual(after['routine_sha256'], before)
        self.assertEqual(after['routine_hash_format'], 'sha256-bytes')



    def test_range_total_order_and_orphans_are_rejected_on_read(self):
        self.imported()
        with tracking.connect(self.root, True) as conn:
            conn.execute('UPDATE function_ranges SET byte_size=5 WHERE ordinal=0')
        with self.assertRaisesRegex(ValueError, 'total disagrees'):
            tracking.snapshot(self.root)
        with tracking.connect(self.root, True) as conn:
            conn.execute('UPDATE function_ranges SET byte_size=4,ordinal=2 WHERE ordinal=0')
        with self.assertRaisesRegex(ValueError, 'ordinals'):
            tracking.snapshot(self.root)
        with contextlib.closing(sqlite3.connect(self.root / 'database/decomp.db')) as conn, conn:
            conn.execute('DELETE FROM function_ranges')
            conn.execute('INSERT INTO function_ranges VALUES(9999,0,4256,4)')
        with self.assertRaisesRegex(ValueError, 'Orphan'):
            tracking.snapshot(self.root)

    def test_shared_code_is_counted_once_and_gaps_never_contribute(self):
        self.assertEqual(self.invoke('add-candidate', '0x10a0', '--code-range', '0x1084:4',
                                     '--code-range', '0x10a0:4'), 0)
        snap = tracking.snapshot(self.root)
        self.assertEqual(snap['summary']['recorded_extent_bytes'], 20)
        self.assertEqual(snap['summary']['summed_extent_bytes'], 24)
        self.assertEqual(snap['summary']['overlap_bytes'], 4)

    def test_unknown_entries_and_legacy_manual_hashes_are_also_authenticated(self):
        self.assertEqual(self.invoke('add-candidate'), 0)
        with tracking.connect(self.root, True) as conn:
            conn.execute('UPDATE functions SET rva=12288 WHERE rva=4256')
        with self.assertRaisesRegex(ValueError, 'invalid authenticated entry'):
            tracking.audit(self.root)
        with tracking.connect(self.root, True) as conn:
            conn.execute('UPDATE functions SET rva=4256 WHERE rva=12288')
        self.assertEqual(self.invoke('describe', '0x10a0', '--size', '8'), 0)
        with tracking.connect(self.root, True) as conn:
            conn.execute("UPDATE functions SET routine_sha256=? WHERE rva=4256", ('b' * 64,))
        with self.assertRaisesRegex(ValueError, 'code range/hash mismatch'):
            tracking.audit(self.root)

    def test_parser_and_numeric_guards_precede_any_mutation(self):
        for ranges in [[], [dict(rva=0x10a0, byte_size=True)],
                       [dict(rva=-1, byte_size=4)], [dict(rva=0xffffffff, byte_size=2)]]:
            with self.assertRaises(ValueError):
                validate_ranges(0x10a0, ranges)
        before = (self.root / 'database/decomp.db').read_bytes()
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit):
            db.main(['add-candidate', '0x10a0', '--size', '8', '--code-range', '0x10a0:8',
                     '--confidence', 'fixture', '--evidence', 'docs/ghidra/evidence.md'])
        self.assertEqual((self.root / 'database/decomp.db').read_bytes(), before)






if __name__ == '__main__':
    unittest.main()
