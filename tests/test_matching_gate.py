"""Index isolation and pinned toolchain rejection tests."""
from contextlib import redirect_stdout
import io
import json
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from matching_fixture import fixture
from matching_build import toolchain
from matching_core import sha
from windows_tracking import migrate
from workflow import legacy_staged_check as staged_check

class MatchingGateTests(unittest.TestCase):
    def test_toolchain_modified_file_rejected(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp); (root/'decomp').mkdir(); compiler=root/'compiler'; compiler.mkdir()
            (compiler/'CL.EXE').write_bytes(b'pinned fixture')
            (root/'decomp/toolchain.lock.json').write_text(json.dumps({'files':{'CL.EXE':sha(b'pinned fixture')}}))
            with patch.dict(os.environ,{'IGNITION_VC42':str(compiler)}):
                self.assertEqual(toolchain(root),compiler)
                (compiler/'CL.EXE').write_bytes(b'changed')
                with self.assertRaises(ValueError): toolchain(root)
                (compiler/'CL.EXE').unlink()
                with self.assertRaises(ValueError): toolchain(root)

    @unittest.skipUnless(sys.platform == 'linux', 'Linux workspace launcher')
    def test_plain_commit_enters_launcher_once(self):
        with tempfile.TemporaryDirectory() as temp:
            workspace = Path(temp)
            root = workspace/'repo'
            hooks = root/'.githooks'
            hooks.mkdir(parents=True)
            shutil.copy2(Path(__file__).resolve().parents[1]/'.githooks/pre-commit', hooks)
            subprocess.run(['git', 'init', '-q', root], check=True)
            subprocess.run(['git', 'config', 'core.hooksPath', '.githooks'], cwd=root, check=True)
            (workspace/'run-build-scratch.py').write_text(
                "import os, sys\nfrom pathlib import Path\n"
                "assert sys.argv[1] == '--'\nPath('launched').touch(exist_ok=False)\n"
                "os.environ['RACING_BUILD_SCRATCH'] = 'guarded'\nos.execvp(sys.argv[2], sys.argv[2:])\n")
            uv = workspace/'uv'
            uv.write_text('#!/bin/sh\n' + """test "$RACING_BUILD_SCRATCH" = guarded &&
test "$*" = 'run --frozen python tools/workflow.py check --staged'
""")
            uv.chmod(0o755)
            env = dict(os.environ, PATH=str(workspace)+os.pathsep+os.environ['PATH'])
            for key in ('GIT_INDEX_FILE', 'GIT_DIR', 'GIT_WORK_TREE', 'RACING_BUILD_SCRATCH'):
                env.pop(key, None)
            commit = ['git', '-c', 'user.name=Fixture', '-c', 'user.email=fixture@example.invalid',
                      'commit', '--allow-empty', '-qm', 'test: exercise normal hook']
            subprocess.run(commit, cwd=root, env=env, check=True)
            self.assertTrue((root/'launched').exists())
            subprocess.run(commit, cwd=root, env=dict(env, RACING_BUILD_SCRATCH='guarded'), check=True)

    def test_staged_checker_receives_index_not_worktree(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp); fixture(root); migrate(root)
            def git(*args):
                subprocess.run(['git','-C',str(root),*args],check=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
            git('init'); git('config','user.email','fixture@example.invalid'); git('config','user.name','Fixture')
            git('config','core.hooksPath',str(root/'no-hooks'))
            git('add','.'); git('commit','-m','test: baseline')
            source=root/'decomp/src/mem.c'; source.write_text('staged source')
            git('add','decomp/src/mem.c'); source.write_text('unstaged source')
            real_run=subprocess.run
            checked=[]
            def validate(command,**kwargs):
                if 'tools/port_private.py' in command and 'verify' in command:
                    staged=Path(kwargs['cwd'])
                    self.assertEqual((staged/'decomp/src/mem.c').read_text(),'staged source')
                    self.assertEqual((staged/'Ignition/Ignition/IGN_WIN.EXE').read_bytes(),(root/'Ignition/Ignition/IGN_WIN.EXE').read_bytes())
                    self.assertFalse((staged/'Ignition').is_symlink())
                    self.assertEqual(kwargs['env']['IGNITION_MATCH_WINEPREFIX'], str(root/'private'))
                    checked.append(True)
                    return subprocess.CompletedProcess(command,0)
                return real_run(command,**kwargs)
            with patch.dict(os.environ, {'IGNITION_MATCH_WINEPREFIX': str(root/'private')}), \
                    patch('workflow.subprocess.run',side_effect=validate),redirect_stdout(io.StringIO()):
                staged_check(root)
            self.assertEqual(checked,[True])
            self.assertEqual(source.read_text(),'unstaged source')

    def test_adopted_initializer_debug_recipe_helper_and_evidence_cannot_disappear(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp); fixture(root); migrate(root)
            required = ['decomp/lisa_initializer_debug.json', 'tools/lisa_initializer_debug.py',
                        'docs/ghidra/windows_lisa_initializer_debug_absence.md']
            for name in required:
                path = root/name; path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text('test fixture')
            def git(*args):
                subprocess.run(['git', '-C', str(root), *args], check=True,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            git('init'); git('config', 'user.email', 'fixture@example.invalid')
            git('config', 'user.name', 'Fixture'); git('config', 'core.hooksPath', str(root/'no-hooks'))
            git('add', '.'); git('commit', '-m', 'test: adopted debug fixture')
            for name in required:
                git('rm', name)
                with self.subTest(missing=name), self.assertRaisesRegex(ValueError, 'initializer debug evidence'):
                    staged_check(root)
                git('restore', '--source=HEAD', '--staged', '--worktree', name)

    def test_adopted_graphics_fpo_recipe_helper_and_evidence_cannot_disappear(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp); fixture(root); migrate(root)
            required = ['decomp/graphics_fpo_parameters.json', 'tools/graphics_fpo_parameters.py',
                        'docs/ghidra/windows_graphics_fpo_parameters.md']
            for name in required:
                path = root/name; path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text('test fixture')
            def git(*args):
                subprocess.run(['git', '-C', str(root), *args], check=True,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            git('init'); git('config', 'user.email', 'fixture@example.invalid')
            git('config', 'user.name', 'Fixture'); git('config', 'core.hooksPath', str(root/'no-hooks'))
            git('add', '.'); git('commit', '-m', 'test: adopted graphics metadata')
            for name in required:
                git('rm', name)
                with self.subTest(missing=name), self.assertRaisesRegex(ValueError, 'graphics FPO parameter evidence'):
                    staged_check(root)
                git('restore', '--source=HEAD', '--staged', '--worktree', name)

if __name__=='__main__': unittest.main()
