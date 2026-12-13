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
from port_records import bootstrap, populate, validate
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
