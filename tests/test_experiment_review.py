"""Experiment evidence cannot turn setup failures or local renames into recovery."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import experiment_review as review
from matching_core import Coff, sha
from test_code_labels import labelled_coff
from test_matching import coff


def spec():
    return dict(schema_version=1, root_rva='0x1000', owners=['decomp/test.c'],
                allowed_input_changes=['decomp/test.c'], hypothesis='One real source change alters allocation',
                evidence=['build/evidence.txt'], ordering_evidence=['build/order.txt'],
                first_mismatch=dict(rva='0x1000', description='First MOV uses EAX instead of ECX'),
                prediction=dict(rva='0x1000', kind='code_changes', description='First MOV changes register'),
                compiler_context=dict(frontend='C', linkage='cdecl', historical_language_confidence='unknown',
                                      assumptions=['Original language unknown'],
                                      calibration_evidence=['build/calibration.txt']), dependencies=[])


class ExperimentEvidenceTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.source = 'decomp/test.c'
        self.write(self.source, 'void test(void) {}\n')
        self.write('decomp/matching.json', '{}')
        for name in ('evidence', 'order', 'calibration'):
            self.write('build/' + name + '.txt', name)
        subprocess.run(['git', 'init', '-q', str(self.root)], check=True)
        self.functions = [dict(rva=0x1000, symbol_name='test', source_path=self.source,
                               analysis_stage='reconstructed', code_ranges=[dict(rva=0x1000, byte_size=6)])]

    def write(self, name, data):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data if isinstance(data, bytes) else data.encode())
        return path

    def inputs(self):
        return {n: review.digest(self.root, n) for n in (self.source, 'decomp/matching.json')}

    def snapshot(self, name):
        subprocess.run(['git', '-C', str(self.root), 'add', '--', 'decomp'], check=True)
        tree = subprocess.check_output(['git', '-C', str(self.root), 'write-tree'], text=True).strip()
        ref = 'refs/candidates/' + name
        subprocess.run(['git', '-C', str(self.root), 'update-ref', ref, tree, '0' * 40], check=True)
        return ref

    def manifest(self, name, payload=None, failed=False, frontend='/TC'):
        obj = 'build/' + name + '/test.obj'
        log = 'build/' + name + '/test.log'
        path = 'build/' + name + '/build.json'
        self.write(log, 'Compiler failure' if failed else 'Compiler output')
        if not failed:
            self.write(obj, coff() if payload is None else payload)
        item = dict(object=obj, log=log, sha256=None if failed else review.digest(self.root, obj),
                    exit_code=int(failed), command=['cl', frontend, '/Fo' + review.windows_path(self.root / obj),
                                                   review.windows_path(self.root / self.source)])
        self.write(path, json.dumps(dict(inputs=self.inputs(), toolchain_lock="fixture-lock", objects={self.source: item})))
        artifacts = {path: review.digest(self.root, path), log: review.digest(self.root, log)}
        if not failed:
            artifacts[obj] = review.digest(self.root, obj)
        result = dict(inputs=self.inputs(), artifacts=artifacts,
                      functions=[dict(rva=0x1000, state='blocked' if failed else 'relocation_match')])
        self.write('build/' + name + '/comparison.json', json.dumps(result))
        return self.root / path, result

    def plan(self):
        self.write('build/spec.json', json.dumps(spec()))
        baseline, _ = self.manifest('baseline')
        ref = self.snapshot('baseline')
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', side_effect=lambda root: self.inputs()), \
                patch('workflow.audit', return_value={}), \
                patch('workflow.matching_targets', return_value={'ranked': [], 'unranked': []}):
            return review.prepare(self.root, 'build/spec.json', baseline, ref, 'build/plan.json')

    def trial(self, failed=False, frontend='/TC', payload=None):
        self.plan()
        self.write(self.source, 'void test(void) { /* candidate */ }\n')
        ref = self.snapshot('candidate')
        manifest, comparison = self.manifest('candidate', failed=failed, frontend=frontend, payload=payload)
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', side_effect=lambda root: self.inputs()), \
                patch.object(review, 'build', return_value=manifest), \
                patch('verify_matching.run', return_value=comparison) as compare:
            result = review.execute(self.root, 'build/plan.json', ref, 'build/review.json')
        compare.assert_called_once_with(self.root, [0x1000], manifest, False)
        return result

    def qualifier_plan(self):
        # Portable three-build control for the 0x2A8D0 volatile-output trial.
        self.functions[0]['rva'] = 0x2A8D0
        self.functions[0]['code_ranges'][0]['rva'] = 0x2A8D0
        self.functions.append(dict(self.functions[0], rva=0x407C0, symbol_name='sibling'))
        declaration = spec()
        for row in (declaration['prediction'], declaration['first_mismatch']):
            row['rva'] = 0x2A8D0
        declaration['root_rva'] = 0x2A8D0
        production_source = (self.root / self.source).read_text()
        self.write(self.source, 'void test(volatile int *out) { *out = 1; }')
        parent_ref = self.snapshot('volatile-output')
        self.parent_obj = coff(code=b'\xb8\x01\x00\x00\x00\xc3')
        parent, _ = self.qualifier_manifest('parent', self.parent_obj, 'different')
        declaration['parent_candidate'] = dict(manifest=review.relative(self.root, parent), source_ref=parent_ref)
        self.write(self.source, production_source)
        baseline_ref = self.snapshot('production')
        baseline, _ = self.qualifier_manifest('production', coff(code=b'\xc3'), 'relocation_match')
        self.write('build/spec.json', json.dumps(declaration))
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', return_value=self.inputs()), \
                patch('workflow.target_view', return_value={}):
            return review.prepare(self.root, 'build/spec.json', baseline, baseline_ref, 'build/plan.json')

    def qualifier_manifest(self, name, obj, sibling_state):
        path, comparison = self.manifest(name, payload=obj)
        comparison.update(target_sha256='authenticated fixture', inventory_sha256=sha(review.canonical(self.functions).encode()),
                          functions=[dict(rva=0x2A8D0, state='different'),
                                     dict(rva=0x407C0, state=sibling_state)])
        self.write('build/' + name + '/comparison.json', json.dumps(comparison))
        return path, comparison

    def qualifier_trial(self, sibling_state):
        self.qualifier_plan()
        self.write(self.source, 'void test(int *out) { *out = 1; }')
        candidate_ref = self.snapshot('ordinary-output')
        path, comparison = self.qualifier_manifest('ordinary', self.parent_obj, sibling_state)
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', return_value=self.inputs()), \
                patch.object(review, 'build', return_value=path), patch('verify_matching.run', return_value=comparison):
            return review.execute(self.root, 'build/plan.json', candidate_ref, 'build/review.json')

    def test_source_only_followup_with_inherited_context(self):
        prior = self.qualifier_plan()
        parent = prior['parent_candidate']
        policy = 'decomp/matching.json'
        production_source = (self.root/self.source).read_bytes()
        self.write(policy, '{}\n')
        baseline_ref = self.snapshot('updated-production')
        baseline, _ = self.qualifier_manifest('updated-production', coff(code=b'\xc3'), 'relocation_match')
        self.write(self.source, subprocess.check_output(
            ['git', 'show', parent['snapshot']['tree'] + ':' + self.source], cwd=self.root))
        control, _ = self.qualifier_manifest('control', self.parent_obj, 'different')
        wrong_code, _ = self.qualifier_manifest('wrong-code', coff(code=b'\xc3'), 'different')
        self.write(self.source, production_source)
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', side_effect=lambda root: self.inputs()), \
                patch('workflow.target_view', return_value={}):
            def prepare(manifest):
                return review.prepare(self.root, 'build/spec.json', baseline, baseline_ref, 'build/follow.json',
                                      parent_control=manifest)
            for manifest, error in [(None, '--parent-control'), (baseline, 'wrong input closure'),
                                    (parent['manifest'], 'wrong input closure'), (wrong_code, 'complete owner')]:
                with self.subTest(manifest=manifest), self.assertRaisesRegex(ValueError, error):
                    prepare(manifest)
                self.assertFalse((self.root/'build/follow.json').exists())
            plan = prepare(control)
            self.assertEqual(plan['spec']['allowed_input_changes'], [self.source])
            self.assertEqual(plan['parent_control']['inherited_inputs'], {
                policy: {'parent': sha(b'{}'), 'production': sha(b'{}\n')}})
            self.write(self.source, 'void test(int *out) { *out = 1; }')
            ref = self.snapshot('ordinary-on-new-context')
            manifest, report = self.qualifier_manifest('candidate-control-test', self.parent_obj, 'different')
            def execute():
                return review.execute(self.root, 'build/follow.json', ref, 'build/candidate-review.json')
            with patch.object(review, 'build', return_value=manifest) as compile_owner, \
                    patch('verify_matching.run', return_value=report):
                self.write(policy, '{} ')
                with self.assertRaisesRegex(ValueError, 'Undeclared input changes'):
                    execute()
                self.write(policy, '{}\n')
                log = self.root/'build/control/test.log'
                saved = log.read_bytes()
                log.write_bytes(b'changed control')
                with self.assertRaisesRegex(ValueError, 'Changed experiment artifact'):
                    execute()
                log.write_bytes(saved)
                compile_owner.assert_not_called()
                result = execute()
                compile_owner.assert_called_once_with(self.root, [self.source])
            self.assertEqual(result['parent_control'], plan['parent_control'])
            self.assertEqual(result['parent_comparison']['input_changes'], [self.source])
            self.assertEqual(result['production_regression']['regressed_rvas'], [0x407C0])

    def test_2a8d0_volatile_qualifier_compares_with_parent(self):
        result = self.qualifier_trial('relocation_match')
        self.assertEqual(result['prediction']['reference'], 'parent_candidate')
        self.assertFalse(result['prediction']['met'])
        self.assertTrue(result['prediction']['effective_signature_identical'])
        delta, = result['parent_comparison']['functions']
        self.assertTrue(delta['code_bytes_identical'] and delta['references_identical'])
        self.assertFalse(result['owner_diagnostics'][self.source]['functions'][0]['code_bytes_identical'])
        self.assertEqual(result['production_regression']['regressed_rvas'], [])
        self.assertEqual(result['production_regression']['protected_count'], 1)
        self.assertIsNone(result['accepted_progress'])

    def test_parent_sibling_loss_cannot_mask_a_production_regression(self):
        result = self.qualifier_trial('different')
        self.assertFalse(result['prediction']['met'])
        self.assertEqual(result['production_regression']['regressed_rvas'], [0x407C0])
        self.assertEqual(result['owner_regressions'], [0x407C0])

    def test_changed_parent_object_and_moved_parent_ref_fail_before_build(self):
        plan = self.qualifier_plan()
        parent = plan['parent_candidate']
        path = self.root / parent['object']
        original = path.read_bytes()
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', return_value=self.inputs()), patch.object(review, 'build') as build:
            path.write_bytes(original + b'changed')
            with self.assertRaisesRegex(ValueError, 'Changed experiment artifact'):
                review.execute(self.root, 'build/plan.json', 'unused', 'build/review.json')
            path.write_bytes(original)
            subprocess.run(['git', 'update-ref', parent['snapshot']['ref'], plan['baseline_snapshot']['tree']],
                           cwd=self.root, check=True)
            with self.assertRaisesRegex(ValueError, 'snapshot differs|source ref changed'):
                review.execute(self.root, 'build/plan.json', 'unused', 'build/review.json')
            build.assert_not_called()

    def test_prepared_order_equals_resume_view_with_verified_standalone_blocker(self):
        import workflow
        from test_matching_targets import function, snapshot
        data = snapshot(function(0x1000, 9, state='different'), function(0x1010, 3, form='assembly', state='relocation_match'))
        record = dict(rva='0x1000', owner=self.source, reason='Mismatch', revisit_trigger='New caller evidence',
                      evidence={'build/evidence.txt': review.digest(self.root, 'build/evidence.txt')})
        self.write('build/prior/blocker.json', json.dumps(record))
        self.write('build/spec.json', json.dumps(spec()))
        baseline, _ = self.manifest('baseline')
        ref = self.snapshot('baseline')
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', return_value=self.inputs()), \
                patch.object(workflow, 'audit', return_value=data):
            plan = review.prepare(self.root, 'build/spec.json', baseline, ref, 'build/plan.json')
            resumed = workflow.target_view(self.root, nonmatching_only=True)
        self.assertEqual(plan['target_order'], resumed)
        first, = resumed['ranked']
        self.assertEqual(first['rva'], 0x1000)
        self.assertEqual(first['blockers'][0]['evidence'], ['build/prior/blocker.json'])
        self.assertIn('build/prior/blocker.json', plan['artifacts'])

    def test_scoped_pins_preserve_rank_and_explicit_ordering_inputs(self):
        import workflow
        from test_matching_targets import function, snapshot
        data = snapshot(function(0x1000, 9), function(0x1010, 3))
        def blocker(name, number):
            evidence = self.write('build/' + name + '/note', name)
            pin = review.relative(self.root, evidence)
            record = dict(rva=number, owner=self.source, reason=name, revisit_trigger=name,
                          evidence={pin: review.digest(self.root, pin)})
            return self.write('build/' + name + '/blocker.json', json.dumps(record))
        scenery = blocker('scenery', 0x1000)
        audio = blocker('audio', 0x1010)
        declaration = spec()
        self.write('build/spec.json', json.dumps(declaration))
        baseline, _ = self.manifest('production')
        ref = self.snapshot('production')
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', return_value=self.inputs()), \
                patch.object(workflow, 'audit', return_value=data):
            def prepare(name):
                return review.prepare(self.root, 'build/spec.json', baseline, ref, 'build/' + name)
            plan = prepare('plan1.json')
            self.assertEqual(plan['target_order'], workflow.target_view(self.root, nonmatching_only=True))
            self.assertIn(review.relative(self.root, scenery), plan['artifacts'])
            self.assertNotIn(review.relative(self.root, audio), plan['artifacts'])
            scope = {'earlier_targets': [dict(rva=0x1010, owner=self.source, blocker=dict(
                record=review.relative(self.root, audio), record_sha256=review.digest(self.root, audio)))]}
            self.write('build/order.json', json.dumps(scope))
            declaration['ordering_evidence'] = ['build/order.json']
            self.write('build/spec2.json', json.dumps(declaration))
            ordered = review.prepare(self.root, 'build/spec2.json', baseline, ref, 'build/plan2.json')
            self.write('build/audio/note', 'changed')
            review.verify_artifacts(self.root, plan['artifacts'])
            with self.assertRaisesRegex(ValueError, 'audio/note'):
                review.verify_artifacts(self.root, ordered['artifacts'])
            self.write('build/scenery/note', 'changed')
            with self.assertRaisesRegex(ValueError, 'scenery/note'):
                review.verify_artifacts(self.root, plan['artifacts'])

    def test_selected_partial_resumes_and_stale_review_fails_closed(self):
        import workflow
        from integration_handoff import select_continuation
        from test_matching_targets import function, snapshot
        production_source = (self.root / self.source).read_bytes()
        result = self.qualifier_trial('different')
        self.write('decomp/target.json', '{"sha256":"authenticated fixture"}')
        select_continuation(self.root, 'build/review.json')
        self.write(self.source, production_source)
        declaration = review.read(self.root, 'build/spec.json')
        del declaration['parent_candidate']
        self.write('build/default.json', json.dumps(declaration))
        view = snapshot(function(0x2A8D0, 6))
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', return_value=self.inputs()), \
                patch.object(workflow, 'audit', return_value=view):
            def prepare(name):
                return review.prepare(self.root, 'build/default.json', 'build/production/build.json',
                                      'refs/candidates/production', 'build/' + name)
            view['functions'][0]['matching']['fresh'] = False
            with self.assertRaisesRegex(ValueError, 'Refresh with workflow.py complete'):
                prepare('unreviewed.json')
            self.assertFalse((self.root / 'build/unreviewed.json').exists())
            view['functions'][0]['matching']['fresh'] = True
            plan = prepare('follow.json')
            self.assertEqual(plan['parent_candidate']['snapshot'], result['candidate_snapshot'])
            self.assertEqual(plan['continuation']['status'], 'partial')
            self.assertNotIn('integration_parent', plan)
            self.write('build/review.json', '{}')
            with self.assertRaisesRegex(ValueError, 'Cannot resume selected partial'):
                prepare('stale.json')

    def test_partial_hybrid_and_failed_trials_do_not_start_integration(self):
        from integration_handoff import exact_candidate
        for valid, state, form in [(True, 'different', 'c'), (True, 'relocation_match', 'hybrid'),
                                   (False, 'relocation_match', 'c')]:
            with self.subTest(valid=valid, state=state, form=form):
                result = dict(experiment_valid=valid, root_rva=1, candidate_functions=[
                    dict(rva=1, state=state, implementation={'form': form}),
                    dict(rva=2, state='relocation_match', implementation={'form': 'c'})])
                self.assertIsNone(exact_candidate(result))

    def test_blind_mesh_exact_candidate_resumes_with_both_production_regressions(self):
        import workflow
        from test_matching_targets import function, snapshot
        root, dispatcher, formatter = 0x19BD0, 0x34190, 0x407C0
        numbers = (root, dispatcher, formatter)
        self.functions = [dict(self.functions[0], rva=n) for n in numbers]
        declaration = spec()
        declaration['root_rva'] = root
        declaration['prediction']['rva'] = declaration['first_mismatch']['rva'] = root
        self.write('build/spec.json', json.dumps(declaration))
        self.write('decomp/target.json', '{"sha256":"original"}')
        before_source = (self.root / self.source).read_bytes()
        production = self.snapshot('production')
        baseline, before = self.manifest('production')
        states = ('different', 'relocation_match', 'relocation_match')
        before.update(target_sha256='original', inventory_sha256=sha(review.canonical(self.functions).encode()),
                      functions=[dict(rva=n, symbol=name, state=state, implementation={'form': 'c'})
                                 for n, name, state in zip(numbers, ('Race_LoadMeshFiles', 'Race_UpdateSceneryParticles',
                                                                    'Race_FormatLapTime'), states)])
        self.write('build/production/comparison.json', json.dumps(before))
        view = snapshot(function(root, 320, form='hybrid'), function(dispatcher, 496))
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', side_effect=lambda root: self.inputs()), \
                patch.object(workflow, 'audit', return_value=view):
            def prepare(output):
                return review.prepare(self.root, 'build/spec.json', baseline, production, output)
            prepare('build/first-plan.json')
            self.write(self.source, 'void test(void) { /* paired formats */ }')
            ref = self.snapshot('paired-formats')
            mf, after = self.manifest('paired-formats')
            after.update(target_sha256='original', inventory_sha256=before['inventory_sha256'],
                         functions=[dict(row, state=state, reason=reason) for row, state, reason in zip(
                             before['functions'], ('relocation_match', 'different', 'blocked'),
                             ('complete extent and references agree', '500 bytes versus 496',
                              'Unresolved private constant'))])
            after['functions'][0].update(original_size=320, rebuilt_size=320, differing_bytes=0)
            self.write('build/paired-formats/comparison.json', json.dumps(after))
            with patch.object(review, 'build', return_value=mf), patch('verify_matching.run', return_value=after):
                result = review.execute(self.root, 'build/first-plan.json', ref, 'build/custom-review.json')
            handoff = result['integration']
            self.assertEqual([x['rva'] for x in handoff['regressions']], [dispatcher, formatter])
            self.assertEqual(handoff['candidate_snapshot'], result['candidate_snapshot'])
            summary = review.summarize(self.root, ['build/custom-review.json'], 'build/summary.json')
            self.assertEqual(summary['reviews'][0]['integration'], handoff)
            self.assertIsNone(summary['accepted_progress'])
            self.write(self.source, before_source)
            visible = workflow.target_view(self.root, nonmatching_only=True)
            first, other = visible['ranked']
            self.assertEqual(first['state'], 'different')
            self.assertNotIn('integration_candidates', other)
            self.assertEqual(first['integration_candidates'][0]['target']['rebuilt_size'], 320)
            follow = prepare('build/next-plan.json')
            self.assertEqual(follow['target_order'], visible)
            self.assertEqual(follow['parent_candidate']['snapshot'], result['candidate_snapshot'])
            self.assertEqual(follow['integration_parent']['review'], 'build/custom-review.json')
            view['functions'][0]['matching']['state'] = 'relocation_match'
            self.assertEqual(len(workflow.target_view(self.root, nonmatching_only=True)['ranked']), 1)
            view['functions'][0]['matching']['state'] = 'different'
            self.write('build/paired-formats/test.obj', b'tampered')
            stale = workflow.target_view(self.root, nonmatching_only=True)
            self.assertNotIn('integration_candidates', stale['ranked'][0])
            self.assertTrue(any('Changed experiment artifact' in w for w in stale['blocker_warnings']))

    def test_plan_binds_evidence_and_complete_source_tree(self):
        plan = self.plan()
        self.assertEqual(plan['owner_rvas'], [0x1000])
        self.assertEqual(plan['baseline_inputs'], self.inputs())
        self.write('build/evidence.txt', 'changed')
        with self.assertRaisesRegex(ValueError, 'Changed experiment artifact'):
            review.verify_artifacts(self.root, plan['artifacts'])

    def test_changed_or_missing_source_snapshot_rejected(self):
        ref = self.snapshot('original')
        inputs = self.inputs()
        self.write(self.source, 'changed')
        with self.assertRaisesRegex(ValueError, 'Source snapshot differs'):
            review.source_snapshot(self.root, ref, self.inputs())
        inputs['missing.c'] = sha(b'')
        with self.assertRaisesRegex(ValueError, 'Missing source snapshot blob'):
            review.source_snapshot(self.root, ref, inputs)

    def test_snapshot_requires_reachable_candidate_and_nonempty_closure(self):
        for ref, inputs in [('HEAD', self.inputs()), ('refs/candidates/empty', {})]:
            with self.subTest(ref=ref), self.assertRaises(ValueError):
                review.source_snapshot(self.root, ref, inputs)

    def test_artifacts_cannot_escape_checkout_or_overwrite_receipts(self):
        for output in ('../escape.json', 'docs/receipt.json'):
            with self.subTest(output=output), self.assertRaises(ValueError):
                review.retain(self.root, output, {})
        review.retain(self.root, 'build/receipt.json', {'original': True})
        with self.assertRaisesRegex(ValueError, 'already exists'):
            review.retain(self.root, 'build/receipt.json', {})
        self.assertEqual(review.read(self.root, 'build/receipt.json'), {'original': True})

    def test_undeclared_added_deleted_or_modified_input_rejected(self):
        for after in ({'a': 'two'}, {}, {'a': 'one', 'b': 'two'}):
            with self.subTest(after=after), self.assertRaisesRegex(ValueError, 'Undeclared'):
                review.changed_inputs({'a': 'one'}, after, [])

    def test_copied_owner_command_rejected(self):
        manifest, _ = self.manifest('baseline')
        value = review.read(self.root, manifest)
        value['objects'][self.source]['command'][-1] = 'Z:\\scratch\\test.c'
        manifest.write_text(json.dumps(value))
        with self.assertRaisesRegex(ValueError, 'complete production owner'):
            review.build_artifacts(self.root, manifest, [self.source])

    def test_identical_trial_closes_hypothesis_without_accepting_match(self):
        result = self.trial()
        self.assertTrue(result['experiment_valid'])
        self.assertFalse(result['prediction']['met'])
        self.assertTrue(result['prediction']['effective_signature_identical'])
        self.assertIsNone(result['accepted_progress'])
        self.assertIsNone(result['prediction']['specific_prediction_confirmed'])

    def test_compilation_failure_is_not_a_predicted_code_change_or_shared_blocker(self):
        result = self.trial(failed=True)
        self.assertFalse(result['experiment_valid'])
        self.assertIsNone(result['prediction']['met'])
        self.assertEqual(result['owner_regressions'], [0x1000])
        summary = review.summarize(self.root, ['build/review.json'], 'build/summary.json')
        self.assertEqual(summary['shared_owner_blockers'], [])

    def test_conflicted_binding_is_retained_with_owner_and_consumer_rva(self):
        binding = dict(symbol='$T28166', mapped_va=0x479200, status='contradicted',
                       consumers=[dict(rva=0x1000)])
        with patch.object(review, 'review_bindings', return_value=[binding]):
            result = self.trial()
        conflicts = [dict(owner=self.source, symbol='$T28166', mapped_va=0x479200, consumer_rvas=[0x1000])]
        self.assertEqual(result['numeric_binding_conflicts'], conflicts)
        self.assertIn('before qualification', result['next_action'])
        self.assertIsNone(result['accepted_progress'])
        summary = review.summarize(self.root, ['build/review.json'], 'build/summary.json')
        row, = summary['reviews']
        self.assertEqual(row['numeric_binding_conflicts'], conflicts)
        self.assertFalse(row['code_changed'])
        self.assertEqual(row['specific_hypothesis']['status'], 'pending')
        self.assertEqual(row['production_regression'], result['production_regression'])

    def test_wrong_frontend_invalidates_prediction(self):
        result = self.trial(frontend='/TP')
        self.assertFalse(result['experiment_valid'])
        self.assertIsNone(result['prediction']['met'])

    def test_unresolved_decorated_identity_is_not_a_code_change(self):
        result = self.trial(payload=coff().replace(b'_test\0\0\0', b'?test\0\0\0'))
        self.assertIsNone(result['prediction']['met'])
        self.assertEqual(result['prediction']['missing_symbols'], ['_test'])

    def test_summary_rechecks_candidate_source_ref(self):
        self.trial()
        subprocess.run(['git', '-C', str(self.root), 'update-ref', 'refs/candidates/candidate',
                        'refs/candidates/baseline'], check=True)
        with self.assertRaisesRegex(ValueError, 'Source snapshot differs'):
            review.summarize(self.root, ['build/review.json'], 'build/summary.json')

    def test_failed_setup_cannot_start_build(self):
        self.plan()
        self.write('decomp/matching.json', '{"changed": true}')
        ref = self.snapshot('candidate')
        with patch.object(review, 'inventory', return_value=self.functions), \
                patch.object(review, 'input_hashes', side_effect=lambda root: self.inputs()), \
                patch.object(review, 'build') as build:
            with self.assertRaisesRegex(ValueError, 'Undeclared input'):
                review.execute(self.root, 'build/plan.json', ref, 'build/review.json')
        build.assert_not_called()


class ExperimentDiagnosisTests(unittest.TestCase):
    def test_data_and_frame_changes_are_reported_separately_from_code(self):
        original = labelled_coff(label_section=2, storage=2, value=0)
        changed = original.replace(b'data', b'datb')
        delta = review.object_delta(Coff(original), Coff(changed))
        self.assertFalse(delta['raw_data_identical'])
        self.assertTrue(delta['raw_frames_identical'])
        self.assertTrue(delta['functions'][0]['effective_signature_identical'])
        original = original.replace(b'.data\0\0\0', b'.debug$F')
        changed = original.replace(b'data', b'datb')
        delta = review.object_delta(Coff(original), Coff(changed))
        self.assertTrue(delta['raw_data_identical'])
        self.assertFalse(delta['raw_frames_identical'])

    def test_same_offset_own_comdat_label_rename_is_only_identity_change(self):
        before = Coff(labelled_coff())
        after = Coff(labelled_coff().replace(b'Lcase', b'Lnext'))
        delta = review.function_delta(before, after, '_test')
        self.assertTrue(delta['own_label_renames_only'])
        self.assertTrue(delta['effective_signature_identical'])
        self.assertFalse(delta['references_identical'])

    def test_changed_local_offset_external_identity_and_instruction_are_distinct(self):
        for payload in (labelled_coff(value=4), labelled_coff(opcode=0xb8),
                        labelled_coff(storage=2).replace(b'Lcase', b'Lnext')):
            with self.subTest(payload=payload):
                delta = review.function_delta(Coff(labelled_coff()), Coff(payload), '_test')
                self.assertFalse(delta['effective_signature_identical'])
                self.assertFalse(delta['own_label_renames_only'])

    def test_extent_change_is_not_trimmed(self):
        delta = review.function_delta(Coff(coff()), Coff(coff(code=b'\xc3')), '_test')
        self.assertFalse(delta['effective_signature_identical'])
        self.assertEqual((delta['before_size'], delta['after_size']), (6, 1))

    def test_ambiguous_own_label_is_rejected(self):
        with self.assertRaises(ValueError):
            review.function_delta(Coff(labelled_coff()), Coff(labelled_coff(duplicate=True)), '_test')

    def test_historical_language_claim_and_private_abi_require_evidence(self):
        value = spec()
        value['compiler_context']['historical_language_confidence'] = 'confirmed'
        with self.assertRaisesRegex(ValueError, 'separate evidence'):
            review.validate_spec(value)
        value = spec()
        value['private_abi'] = {k: 'documented' for k in ('inputs', 'outputs', 'live_flags', 'continuation',
                                                       'minimum_assembly_boundary', 'high_level_scope', 'revisit_trigger')}
        value['private_abi']['positive_evidence'] = []
        with self.assertRaisesRegex(ValueError, 'positive binary/caller evidence'):
            review.validate_spec(value)

    def test_calibration_string_is_not_an_evidence_list(self):
        value = spec()
        value['compiler_context']['calibration_evidence'] = 'not-a-list'
        with self.assertRaisesRegex(ValueError, 'calibration evidence'):
            review.validate_spec(value)


if __name__ == '__main__':
    unittest.main()
