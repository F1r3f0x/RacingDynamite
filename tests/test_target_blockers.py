import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from target_blockers import attach_blockers


class TargetBlockerTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.owner = 'decomp/src/menu.c'
        self.write(self.owner, 'original')
        subprocess.run(['git', 'init', '-q', self.root], check=True)
        subprocess.run(['git', 'add', '--', self.owner], cwd=self.root, check=True)
        self.tree = subprocess.check_output(['git', 'write-tree'], cwd=self.root, text=True).strip()
        self.record = 'build/first/record.json'
        digest = self.write(self.record, json.dumps({'baseline_commit': self.tree}))
        blocker = dict(record=self.record, record_sha256=digest, reason='Original operand differs',
                       revisit_trigger='When the owner type is recovered')
        scope = 'build/later/scope.json'
        self.scope_hash = self.write(scope, json.dumps(dict(earlier_targets=[dict(
            rva=99, owner=self.owner, blocker=blocker)])))
        self.plan = dict(kind='experiment_plan', spec=dict(dependencies=[], ordering_evidence=[
            str(self.root / scope)]), artifacts={scope: self.scope_hash})
        self.write('build/later/plan.json', json.dumps(self.plan))

    def write(self, name, value):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(value)
        return hashlib.sha256(path.read_bytes()).hexdigest()

    def inspect(self):
        rows = [dict(rva=99, owner=self.owner), dict(rva=100, owner='decomp/src/other.c')]
        return rows, attach_blockers(self.root, rows)

    def test_copy_forward_retains_original_review_tree_and_order(self):
        rows, warnings = self.inspect()
        self.assertEqual(warnings, [])
        self.assertEqual([r['rva'] for r in rows], [99, 100])
        entry, = rows[0]['blockers']
        self.assertEqual(entry['evidence'], [self.record])
        self.assertEqual(entry['input_status'], 'unchanged')
        self.assertNotIn('blockers', rows[1])
        self.write(self.owner, 'modified')
        self.write('decomp/include/shared.h', 'new')
        self.write('decomp/src/other.c', 'unrelated')
        rows, _ = self.inspect()
        self.assertEqual(rows[0]['blockers'][0]['changed_inputs'], ['decomp/include/shared.h', self.owner])

    def test_dependency_is_visible_on_both_affected_targets(self):
        dep = dict(rva='0x64', reason='Protected caller regresses', revisit_trigger='Joint owner proof',
                   evidence=[self.record])
        self.plan['spec'].update(root_rva='0x63', owners=[self.owner], dependencies=[dep])
        self.plan['baseline_snapshot'] = {'tree': self.tree}
        self.plan['artifacts'][self.record] = hashlib.sha256((self.root/self.record).read_bytes()).hexdigest()
        self.write('build/later/plan.json', json.dumps(self.plan))
        rows, warnings = self.inspect()
        self.assertFalse(warnings)
        for row in rows:
            self.assertTrue(any(b['reason'] == dep['reason'] for b in row['blockers']))

    def test_custom_plan_path_must_be_inside_build(self):
        custom = self.root / 'build/later/custom.json'
        (custom.parent/'plan.json').rename(custom)
        rows, _ = self.inspect()
        self.assertNotIn('blockers', rows[0])
        self.assertEqual(attach_blockers(self.root, rows, [custom]), [])
        self.assertEqual(rows[0]['blockers'][0]['input_status'], 'unchanged')
        with self.assertRaisesRegex(ValueError, 'under build'):
            attach_blockers(self.root, rows, [self.owner])

    def test_changed_evidence_is_reported_without_granting_a_blocker(self):
        self.write(self.record, '{}')
        rows, warnings = self.inspect()
        self.assertNotIn('blockers', rows[0])
        self.assertIn('Changed evidence', warnings[0])

    def test_standalone_blocker_survives_resume_and_freezes_its_evidence(self):
        name = 'build/first/blocker.json'
        supporting = 'build/first/original.json'
        record = dict(rva='0x64', owner='decomp/src/other.c', reason='Entry uses ESI',
                      revisit_trigger='New ABI evidence', candidate_snapshot={'tree': self.tree},
                      evidence={supporting: self.write(supporting, '{}')})
        expected = self.write(name, json.dumps(record))
        rows = [dict(rva=100, owner=record['owner'])]
        artifacts = {}
        self.assertEqual(attach_blockers(self.root, rows, artifacts=artifacts), [])
        self.assertEqual(rows[0]['blockers'][0]['evidence'], [name])
        self.assertEqual(artifacts, {name: expected, **record['evidence']})
        self.write(supporting, '{"changed":true}')
        rows, warnings = self.inspect()
        self.assertIn('Changed evidence', warnings[0])
        self.assertNotIn('blockers', rows[1])

    def test_standalone_and_copied_record_cannot_override_a_broken_pin(self):
        path = 'build/first/blocker.json'
        record = dict(rva=99, owner=self.owner, reason='r', revisit_trigger='t',
                      evidence={self.record: hashlib.sha256((self.root/self.record).read_bytes()).hexdigest()},
                      baseline_commit=self.tree)
        pin = self.write(path, json.dumps(record))
        scope = 'build/later/scope.json'
        blocker = dict(record=path, record_sha256=pin, reason='r', revisit_trigger='t')
        self.plan['artifacts'][scope] = self.write(scope, json.dumps(dict(earlier_targets=[
            dict(rva=99, owner=self.owner, blocker=blocker)])))
        self.write('build/later/plan.json', json.dumps(self.plan))
        rows, warnings = self.inspect()
        self.assertFalse(warnings)
        self.assertEqual(len(rows[0]['blockers']), 1)
        self.write(path, json.dumps(dict(record, reason='edited')))
        rows, warnings = self.inspect()
        self.assertTrue(warnings)
        self.assertNotIn('blockers', rows[0])
