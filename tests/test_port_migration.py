import json
from pathlib import Path
import shutil
import sqlite3
from contextlib import closing
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from port_records import bootstrap, populate, refresh, validate
from port_handoff import recover
from port_check import check_files


class MigrationTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        shutil.copytree(ROOT/'tracking',self.root/'tracking')
        (self.root/'database').mkdir()
        shutil.copyfile(ROOT/'database/schema.sql',self.root/'database/schema.sql')

    def test_bootstrap_twice_preserves_local_history(self):
        bootstrap(self.root)
        with closing(sqlite3.connect(self.root/'database/decomp.db')) as c, c:
            c.execute("INSERT INTO matching_runs VALUES (1,'test','{}')")
        bootstrap(self.root)
        with closing(sqlite3.connect(self.root/'database/decomp.db')) as c, c:
            self.assertEqual(c.execute('SELECT count(*) FROM matching_runs').fetchone()[0],1)

    def test_missing_disjoint_range(self):
        path = self.root/'tracking/records/function_ranges.jsonl'
        lines = path.read_bytes().splitlines(keepends=True)
        path.write_bytes(b''.join(lines[:-1]))
        with self.assertRaises(ValueError), closing(sqlite3.connect(':memory:')) as c:
            populate(self.root,c)
            validate(self.root,c)

    def test_stale_baseline(self):
        path = self.root/'tracking/baseline.jsonl'
        path.write_bytes(path.read_bytes().replace(b'relocation_match',b'different',1))
        with self.assertRaisesRegex(ValueError,'digest'):
            bootstrap(self.root)

    def test_stale_patch(self):
        patch = self.root/'tracking/handoffs/selected.patch'
        patch.write_bytes(patch.read_bytes()+b'\n')
        with self.assertRaisesRegex(ValueError,'digest'):
            recover(self.root,'selected')

    def test_excludes_database(self):
        with self.assertRaises(ValueError):
            check_files(self.root,['database/decomp.db'])

    def test_refresh_backs_up_edits_and_keeps_both_histories(self):
        bootstrap(self.root)
        db = self.root/'database/decomp.db'
        with closing(sqlite3.connect(db)) as c, c:
            c.execute("INSERT INTO matching_runs VALUES (8,'test','{}')")
            c.execute("""INSERT INTO verification_runs
                SELECT 9,id,'native','pass',1,'now','a','b','[]','c',NULL,NULL,'test','{}'
                FROM functions ORDER BY id LIMIT 1""")
            c.execute("UPDATE functions SET notes='only in local cache'")
        refresh(self.root)
        bootstrap(self.root)
        refresh(self.root)
        saved, = (self.root/'build/port-cache-backups').glob('*.db')
        with closing(sqlite3.connect(saved)) as previous, closing(sqlite3.connect(db)) as current:
            self.assertEqual(previous.execute('SELECT notes FROM functions LIMIT 1').fetchone()[0],
                             'only in local cache')
            for name in ('matching_runs', 'verification_runs'):
                sql = 'SELECT * FROM '+name
                self.assertEqual(list(previous.execute(sql)), list(current.execute(sql)))

    def test_failed_refresh_keeps_original_database(self):
        bootstrap(self.root)
        db = self.root/'database/decomp.db'
        before = db.read_bytes()
        (self.root/'tracking/records/function_ranges.jsonl').write_text('')
        with self.assertRaises(ValueError):
            refresh(self.root)
        self.assertEqual(db.read_bytes(), before)

    def test_refresh_refuses_to_reassign_existing_verification(self):
        bootstrap(self.root)
        db = self.root/'database/decomp.db'
        with closing(sqlite3.connect(db)) as c, c:
            c.execute("""INSERT INTO verification_runs
                SELECT 1,id,'native','pass',1,'now','a','b','[]','c',NULL,NULL,'test','{}'
                FROM functions ORDER BY id LIMIT 1""")
            c.execute('UPDATE functions SET rva=99999999 WHERE id=(SELECT function_id FROM verification_runs)')
        with self.assertRaisesRegex(ValueError, 'reassign'):
            refresh(self.root)
        with closing(sqlite3.connect(db)) as c:
            self.assertEqual(c.execute('SELECT rva FROM functions f JOIN verification_runs v '
                                       'ON v.function_id=f.id').fetchone(), (99999999,))
