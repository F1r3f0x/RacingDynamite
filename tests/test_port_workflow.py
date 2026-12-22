"""Regression tests for public policy, private receipt paths and gameplay observations."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))

from matching_build import compile_logged
from port_behavior import sha, verify_behavioral_proofs
from port_check import ci_base, preserve
from port_evidence import read_receipt, storage, verify_artifacts
from port_smoke import DISC_SHA256, evaluate, install, quit_race, select_defaults


class PreservationTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.env = patch.dict(os.environ, {k:v for k,v in os.environ.items() if not k.startswith('GIT_')},
                              clear=True)
        self.env.start()
        self.addCleanup(self.env.stop)
        self.git('init', '-q')
        for name in ['tracking/behavior/0x122d0.json', 'tracking/inherited_c.jsonl',
                     'decomp/target.json', 'tracking/baseline.jsonl', 'tracking/import.json']:
            path = self.root/name
            path.parent.mkdir(exist_ok=True, parents=True)
            path.write_text('original')
            self.git('add', name)
        self.git('-c', 'user.name=Fixture', '-c', 'user.email=fixture@example.invalid',
                 '-c', 'commit.gpgSign=false', 'commit', '-qm', 'fixture')

    def git(self, *args):
        return subprocess.check_output(['git', *args], cwd=self.root, text=True).strip()

    def test_deleting_an_acceptance_fails_with_and_without_an_index_snapshot(self):
        self.assertIsNone(ci_base('0'*40, self.root))
        preserve(self.root, 'HEAD')
        self.git('rm', '-q', 'tracking/behavior/0x122d0.json')
        tree = self.git('write-tree')
        for revision in (None, tree):
            with self.assertRaisesRegex(ValueError, 'verdict removed'):
                preserve(self.root, 'HEAD', revision)

    def test_immutable_input_and_unstaged_isolation(self):
        tree = self.git('write-tree')
        for name in ('tracking/import.json', 'tracking/baseline.jsonl', 'decomp/target.json',
                     'tracking/inherited_c.jsonl'):
            with self.subTest(name=name):
                (self.root/name).write_text('changed')
                preserve(self.root, 'HEAD', tree)
                with self.assertRaisesRegex(ValueError, 'Immutable'):
                    preserve(self.root, 'HEAD')
                (self.root/name).write_text('original')


class ProofTests(unittest.TestCase):
    def test_mapped_receipt_survives_removal_of_temporary_checkout(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            path = root/'build/port-receipts/abc.json'
            path.parent.mkdir(parents=True)
            proof = root/'build/port-proofs/abc/run-test'
            proof.mkdir(parents=True)
            old = root/'gone'
            (proof/'path-map.json').write_text(json.dumps({str(old):str(proof)}))
            (proof/'inventory.json').write_text('[]')
            (proof/'image').write_bytes(b'image')
            (proof/'map').write_text('map')
            link = dict(image=str(old/'image'), image_sha256=sha(proof/'image'),
                        artifact_hashes={str(old/'map'):sha(proof/'map')})
            (proof/'link.json').write_text(json.dumps(link))
            path.write_text(json.dumps(dict(tree='abc', port_policy='behavior-v1', proof=str(old),
                inventory='inventory.json', snapshot=sha(proof/'inventory.json'), linked=link['image_sha256'],
                production_link=str(old/'link.json'), behavioral_proofs=[], behavioral_acceptances=0)))
            receipt = read_receipt(path)
            verify_behavioral_proofs(receipt, {})
            self.assertEqual(verify_artifacts(receipt)['link_artifacts'], 1)
            (proof/'map').write_text('changed')
            with self.assertRaisesRegex(ValueError, 'production artifact'):
                verify_artifacts(receipt)
            (proof/'image').write_bytes(b'changed')
            with self.assertRaisesRegex(ValueError, 'image changed'):
                verify_behavioral_proofs(receipt, {})

    def test_identical_copies_do_not_count_existing_hard_links(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root/'a').write_bytes(b'first')
            os.link(root/'a', root/'hardlink')
            (root/'b').write_bytes(b'first')
            (root/'c').write_bytes(b'other')
            info = storage(root)
            self.assertEqual((info['files'], info['identical_copies'], info['duplicate_logical_bytes']),
                             (3, 1, 5))

    def test_compiler_log_captures_failure_and_both_streams(self):
        with tempfile.TemporaryDirectory() as tmp:
            log = Path(tmp)/'compiler.log'
            result = compile_logged([sys.executable, '-c',
                'import os; os.write(1,b"out"); os.write(2,b"err"); raise SystemExit(9)'], log, os.environ)
            self.assertEqual(result.returncode, 9)
            self.assertIsNone(result.stdout)
            self.assertEqual(log.read_bytes(), b'outerr')


class GameplayTests(unittest.TestCase):
    def test_vehicle_sound_data_survives_installation(self):
        class Disc:
            sha256 = DISC_SHA256
            root = 'data'
            def children(self, entry):
                item = dict(directory=False, lba=10, size=6)
                if entry == self.root:
                    return {'SOUND': dict(directory=True), 'AUTORUN.INF': item, 'SETUP.EXE': item}
                return {'ENGINE.INF': item}

            def read(self, offset, size):
                return b'curves'

        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/'game'
            install(Disc(), path)
            self.assertEqual((path/'SOUND/ENGINE.INF').read_bytes(), b'curves')
            self.assertFalse((path/'SETUP.EXE').exists())
            self.assertFalse((path/'AUTORUN.INF').exists())

    def test_default_keys_stop_at_load(self):
        with tempfile.TemporaryDirectory() as tmp:
            trace = Path(tmp)/'trace'
            trace.write_text('sample 80 1 1 0 1 0 0 0 0 8\n')
            def key(*args, **kwargs):
                trace.write_text('sample 1800 1 1 0 0 2 0 0 6 1700\n')
            with patch('port_smoke.tap_key', side_effect=key) as tap, \
                    patch('port_smoke.clear_num_lock') as clear, patch('port_smoke.time.sleep'), \
                    patch('port_smoke.time.monotonic', side_effect=range(20)), \
                    patch('port_smoke.subprocess.Popen') as process:
                process.poll.return_value = None
                select_defaults(process, trace, Path(tmp)/'keys', {'DISPLAY': ':fixture'})
                clear.assert_called_once_with(':fixture')
                tap.assert_called_once_with(':fixture', 'Return')

    def test_pause_keys_require_an_active_non_demo_race(self):
        with tempfile.TemporaryDirectory() as tmp:
            trace, log = Path(tmp)/'trace', Path(tmp)/'log'
            with patch('port_smoke.tap_key') as tap, patch('port_smoke.time.sleep'), \
                    patch('port_smoke.subprocess.Popen') as process:
                process.poll.return_value = None
                trace.write_text('sample 160 1 1 0 0 0 1 1 5 16\n')
                quit_race(process, trace, log, {'DISPLAY': ':fixture'})
                tap.assert_not_called()
                trace.write_text('sample 160 1 1 0 0 0 1 0 5 16\n')
                quit_race(process, trace, log, {'DISPLAY': ':fixture'})
                self.assertEqual([call.args[1] for call in tap.call_args_list],
                                 ['Escape', 'Down', 'Down', 'Return', 'y'])

    def test_start_acceleration_uses_the_frame_clock_across_the_race_clock_reset(self):
        from port_smoke import start_acceleration

        grid = dict(time=100, seconds=.1, countdown=4)
        first_green = dict(time=5550, seconds=5.56, countdown=-1)
        after_reset = dict(time=5590, seconds=.04, countdown=-1)
        end = dict(time=7260, seconds=1.71, countdown=-1)
        sample = iter((grid, first_green, after_reset, end)).__next__
        with patch('port_smoke.held_key') as hold, patch('port_smoke.time.sleep'):
            self.assertEqual(start_acceleration(':fixture', sample),
                             dict(grid=grid, green=first_green, end=end))
        hold.assert_called_once_with(':fixture', 'Up')

    def test_no_credit_for_early_clean_exit_or_stalled_window(self):
        self.assertFalse(evaluate(['sample 100 1 1 0 1 0 0 0 0 5', 'exit 110 0'])[0])
        self.assertFalse(evaluate(['sample 40 0 1 0 1 0 0 0 0 1', 'sample 90 0 1 0 1 0 0 0 0 2',
                                   'deadline 120'])[0])
        with self.assertRaisesRegex(ValueError, 'Incomplete'):
            evaluate([])

    def test_race_requires_interactive_state_sequence_and_live_frames(self):
        lines = ['sample 40 1 1 1 0 0 0 0 0 4', 'sample 80 1 1 0 1 0 0 0 0 8',
                 'sample 120 1 1 0 0 2 0 0 0 12', 'sample 160 1 1 0 0 0 1 0 5 16',
                 'sample 200 1 1 0 0 0 1 0 5 20', 'sample 240 1 1 0 1 0 0 0 0 24']
        progress, _, ok = evaluate(lines+['exit 300 0'])
        self.assertTrue(ok)
        self.assertEqual(list(progress), ['startup','menu','load','race','return'])
        demo = [line.replace(' 1 0 5 ', ' 1 1 5 ') for line in lines]
        self.assertNotIn('race', evaluate(demo+['deadline 300'])[0])
        self.assertFalse(evaluate(lines+['exit 300 1'])[2])
