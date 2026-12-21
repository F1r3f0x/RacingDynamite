"""Tests for non-decomp fast-qualification gating and reused receipt resolution."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

import port_evidence
import port_private


def _git(repo, *args):
    return subprocess.check_output(['git', '-C', str(repo), *args], text=True).strip()


def _init_repo(repo):
    _git(repo, 'init', '-b', 'master')
    _git(repo, 'config', 'user.email', 'test@example.invalid')
    _git(repo, 'config', 'user.name', 'Test')
    for rel, content in {
        'README.md': 'hello\n',
        'docs/note.md': 'note\n',
        'decomp/src/main.c': 'int main(void) { return 0; }\n',
        'tracking/behavior/0x1000.json': '{}\n',
        'tests/test_dummy.py': 'import gate_helper\n',
        'tools/port_private.py': 'import gate_mid\n',
        'tools/gate_mid.py': 'pass\n',
        'tools/gate_helper.py': 'pass\n',
        'tools/standalone.py': 'import gate_mid\n',
        'tools/standalone_sub.py': 'import standalone\n',
    }.items():
        path = repo / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content)
    _git(repo, 'add', '.')
    _git(repo, 'commit', '-m', 'init')


def _stage_and_copy(repo, tmp):
    tree = _git(repo, 'write-tree')
    copy = Path(tmp) / 'copy'
    copy.mkdir()
    subprocess.run(['git', '-C', str(repo), 'checkout-index', '--all', f'--prefix={copy}/'], check=True)
    return tree, copy


class NonDecompGateTests(unittest.TestCase):
    def test_docs_and_standalone_tools_skip_full_rebuild(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td) / 'repo'
            repo.mkdir()
            _init_repo(repo)
            (repo / 'docs/note.md').write_text('updated\n')
            (repo / 'README.md').write_text('updated\n')
            (repo / 'tools/standalone.py').write_text('import gate_mid\n# comment\n')
            (repo / 'tools/standalone_sub.py').write_text('import standalone\n# comment\n')
            (repo / 'tools/new_helper.py').write_text('print("hi")\n')
            _git(repo, 'add', '.')
            tree, copy = _stage_and_copy(repo, td)
            changed = port_private.non_decomp_paths(repo, 'HEAD', tree, copy)
            self.assertEqual(
                sorted(changed),
                ['README.md', 'docs/note.md', 'tools/new_helper.py', 'tools/standalone.py', 'tools/standalone_sub.py'],
            )

    def test_port_cpp_files_skip_full_rebuild(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td) / 'repo'
            repo.mkdir()
            _init_repo(repo)
            for rel, content in {
                'port/CMakeLists.txt': 'cmake_minimum_required(VERSION 3.22)\n',
                'port/core/include/rd/core/engine.hpp': 'namespace rd {}\n',
                'port/core/src/engine.cpp': '// engine\n',
            }.items():
                p = repo / rel
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_text(content)
            _git(repo, 'add', 'port/')
            tree, copy = _stage_and_copy(repo, td)
            changed = port_private.non_decomp_paths(repo, 'HEAD', tree, copy)
            self.assertEqual(
                sorted(changed),
                ['port/CMakeLists.txt', 'port/core/include/rd/core/engine.hpp', 'port/core/src/engine.cpp'],
            )
            (repo / 'decomp/src/main.c').write_text('int main(void) { return 1; }\n')
            _git(repo, 'add', 'decomp/src/main.c')
            second = Path(td) / 'second'
            second.mkdir()
            tree2, copy2 = _stage_and_copy(repo, second)
            self.assertIsNone(port_private.non_decomp_paths(repo, 'HEAD', tree2, copy2))

    def test_decomp_tracking_tests_and_gate_tools_require_full_gate(self):
        for rel in (
            'decomp/src/main.c',
            'tracking/behavior/0x1000.json',
            'tests/test_dummy.py',
            'tools/port_private.py',
            'tools/gate_mid.py',
            'tools/gate_helper.py',
        ):
            with self.subTest(path=rel), tempfile.TemporaryDirectory() as td:
                repo = Path(td) / 'repo'
                repo.mkdir()
                _init_repo(repo)
                (repo / rel).write_text((repo / rel).read_text() + '\n# changed\n')
                _git(repo, 'add', rel)
                tree, copy = _stage_and_copy(repo, td)
                self.assertIsNone(port_private.non_decomp_paths(repo, 'HEAD', tree, copy))

    def test_removing_import_in_staged_tree_still_triggers_full_gate(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td) / 'repo'
            repo.mkdir()
            _init_repo(repo)
            (repo / 'tools/port_private.py').write_text('# removed import\n')
            (repo / 'tools/gate_mid.py').write_text('# edited\n')
            _git(repo, 'add', 'tools/gate_mid.py')
            tree, copy = _stage_and_copy(repo, td)
            self.assertIsNone(port_private.non_decomp_paths(repo, 'HEAD', tree, copy))

    def test_force_env_disables_fast_path(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td) / 'repo'
            repo.mkdir()
            _init_repo(repo)
            (repo / 'docs/note.md').write_text('updated\n')
            _git(repo, 'add', 'docs/note.md')
            tree, copy = _stage_and_copy(repo, td)
            with patch.dict(os.environ, {'RACING_FORCE_FULL_GATE': '1'}):
                self.assertIsNone(port_private.non_decomp_paths(repo, 'HEAD', tree, copy))

    def test_syntax_error_fails_closed(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td) / 'repo'
            repo.mkdir()
            _init_repo(repo)
            (repo / 'tests/test_dummy.py').write_text('def broken(:\n')
            (repo / 'tools/standalone.py').write_text('# harmless edit\n')
            _git(repo, 'add', '.')
            tree, copy = _stage_and_copy(repo, td)
            self.assertIsNone(port_private.non_decomp_paths(repo, 'HEAD', tree, copy))

    def test_read_receipt_resolves_proof_tree_and_rejects_invalid_value(self):
        parent_tree = 'a' * 40
        child_tree = 'b' * 40
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            proof = root / 'build/port-proofs' / parent_tree / 'run-abc123'
            link = proof / 'build/production-link/deadbeef/result.json'
            link.parent.mkdir(parents=True)
            link.write_text('{}')
            receipts = root / 'build/port-receipts'
            receipts.mkdir(parents=True)

            # Reused child receipt resolves to parent_tree proof dir.
            child_path = receipts / f'{child_tree}.json'
            child_path.write_text(json.dumps({
                'port_policy': 'behavior-v1',
                'tree': child_tree,
                'proof_tree': parent_tree,
                'proof_layout': 'standard',
                'proof': f'/old/prefix/{parent_tree}/run-abc123',
                'production_link': f'/old/prefix/{parent_tree}/run-abc123/build/production-link/deadbeef/result.json',
            }))
            loaded = port_evidence.read_receipt(child_path)
            self.assertEqual(loaded['proof'], str(proof))
            self.assertEqual(loaded['production_link'], str(link))

            # Backwards compatibility when proof_tree is omitted.
            parent_path = receipts / f'{parent_tree}.json'
            parent_path.write_text(json.dumps({
                'port_policy': 'behavior-v1',
                'tree': parent_tree,
                'proof_layout': 'standard',
                'proof': f'/old/prefix/{parent_tree}/run-abc123',
                'production_link': f'/old/prefix/{parent_tree}/run-abc123/build/production-link/deadbeef/result.json',
            }))
            self.assertEqual(port_evidence.read_receipt(parent_path)['proof'], str(proof))

            # Reject invalid proof_tree.
            bad_path = receipts / f'{child_tree}.json'
            bad_path.write_text(json.dumps({
                'port_policy': 'behavior-v1',
                'tree': child_tree,
                'proof_tree': '../escape',
                'proof_layout': 'standard',
                'proof': f'/old/prefix/{parent_tree}/run-abc123',
                'production_link': f'/old/prefix/{parent_tree}/run-abc123/build/production-link/deadbeef/result.json',
            }))
            with self.assertRaisesRegex(ValueError, 'Invalid proof tree'):
                port_evidence.read_receipt(bad_path)


if __name__ == '__main__':
    unittest.main()
