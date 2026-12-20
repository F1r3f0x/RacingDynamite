import copy
import hashlib
import json
import os
import shutil
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
from port_behavior import check_result, compiled_language, records, require_promotion, sha
from port_inventory import pending_reviews
from port_records import encode
from matching_build import windows_path


class BehavioralGateTests(unittest.TestCase):
    def setUp(self):
        record = records(ROOT)[0x4bb90]
        self.record = copy.deepcopy(record)
        passed = dict(final_equal=True, ordered_writes_equal=True)
        cases = [dict(case='example', comparisons=dict(candidate=passed, negative=dict(final_equal=False)))]
        self.record['review'].update(cases=1, mutation_detections=1,
                                     cases_sha256=hashlib.sha256(encode(cases).encode()).hexdigest())
        row = dict(rva=record['rva'], symbol=record['symbol'], implementation=dict(form='c'))
        self.evidence = dict(target='original', sources=dict(candidate='owner', negative='mutation'),
                             production_link_sha256='production', candidate_comparison=dict(root=row),
                             native=dict(candidate=dict(exit_code=0), negative=dict(exit_code=42)), cases=cases)

    def check(self):
        check_result(self.record, self.evidence, 'original', 'owner', 'production')

    def test_positive_and_stale_link(self):
        self.check()
        self.evidence['production_link_sha256'] = 'old'
        with self.assertRaisesRegex(ValueError, 'inputs'):
            self.check()

    def test_ordered_write_failure(self):
        self.evidence['cases'][0]['comparisons']['candidate']['ordered_writes_equal'] = False
        with self.assertRaisesRegex(ValueError, 'Differential'):
            self.check()

    def test_wrong_depth_must_fail(self):
        self.evidence['cases'][0]['comparisons']['negative']['final_equal'] = True
        with self.assertRaisesRegex(ValueError, 'Differential'):
            self.check()

    def test_native_control_must_reach_expected_failure(self):
        self.evidence['native']['negative']['exit_code'] = 1
        with self.assertRaisesRegex(ValueError, 'Native'):
            self.check()

    def test_smaller_contract_and_stale_owner(self):
        self.evidence['cases'].clear()
        with self.assertRaisesRegex(ValueError, 'Differential'):
            self.check()
        self.evidence['sources']['candidate'] = 'other'
        with self.assertRaisesRegex(ValueError, 'inputs'):
            self.check()

    def test_pending_conversion_and_stale_receipt(self):
        baseline = [dict(rva=1, form='assembly', owner='a.c', state='relocation_match'),
                    dict(rva=2, form='c', owner='old.cpp', state='relocation_match'),
                    dict(rva=3, form='c', owner='b.c', state='relocation_match'),
                    dict(rva=4, form='c', owner='a.c', state='different')]
        rows = [dict(rva=r['rva'], form='c', owner='port.c') for r in baseline]
        self.assertEqual(pending_reviews(baseline, rows, {3}, {}), [1, 2])
        self.assertEqual(pending_reviews(baseline, rows, {3}, {1, 2}), [])
        self.assertEqual(pending_reviews(baseline, rows, set(), {1, 2}), [3])
        receipt = dict(tree='tree', pending_behavioral_rvas=[1], behavioral_acceptances=0, behavioral_proofs=[])
        with self.assertRaises(ValueError):
            require_promotion(receipt, 'tree', {})
        receipt['pending_behavioral_rvas'] = []
        with self.assertRaises(ValueError):
            require_promotion(receipt, 'another tree', {})
        with self.assertRaises(ValueError):
            require_promotion(receipt, 'tree', {1})

    def test_promotion_rechecks_link_and_replay_files(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            link = root/'link.json'
            link.write_text('{}')
            result = root/'result.json'
            result.write_text(json.dumps(dict(production_link_sha256=sha(link))))
            accepted = {1: {'owner': 'test.c'}}
            for name in ('production.json', 'candidate.json'):
                (root/name).write_text(name)
            proofs = {name: sha(root/name) for name in ('production.json', 'candidate.json')}
            proof = dict(rva=1, result=result.name, sha256=sha(result), frontend='C',
                         owner='test.c', compiler_manifests=proofs)
            receipt = dict(tree='tree', proof=str(root), production_link=str(link),
                           pending_behavioral_rvas=[], behavioral_acceptances=1, behavioral_proofs=[proof])
            require_promotion(receipt, 'tree', accepted)
            proof['frontend'] = 'C++'
            with self.assertRaisesRegex(ValueError, 'compiler proof'):
                require_promotion(receipt, 'tree', accepted)
            proof['frontend'] = 'C'
            (root/'candidate.json').write_text('foreign')
            with self.assertRaisesRegex(ValueError, 'compiler manifests'):
                require_promotion(receipt, 'tree', accepted)
            (root/'candidate.json').write_text('candidate.json')
            link.write_text('changed')
            with self.assertRaisesRegex(ValueError, 'link evidence'):
                require_promotion(receipt, 'tree', accepted)
            result.write_text('{}')
            with self.assertRaisesRegex(ValueError, 'replay evidence'):
                require_promotion(receipt, 'tree', accepted)

    def test_executed_frontend(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            owner = 'decomp/unit.c'
            (root/'decomp').mkdir()
            (root/owner).write_text('int callback(void) { return 1; }')
            lock = root/'decomp/toolchain.lock.json'
            lock.write_text('{}')
            manifest = root/'build/matching/trial/build.json'
            obj = manifest.with_name('unit.obj')
            compiler = root/'vc42'
            flags = ['/nologo', '/c', '/TC', '/O2']
            args = [str(compiler/'bin/CL.EXE'), *flags, '/I'+windows_path(root/'decomp/include'),
                    '/Fo'+windows_path(obj), windows_path(root/owner)]
            if os.name != 'nt':
                args.insert(0, shutil.which('wine'))
            item = dict(command=args.copy(), exit_code=0, object=obj.relative_to(root).as_posix())
            build = dict(objects={owner: item}, inputs={owner: sha(root/owner)}, toolchain_lock=sha(lock),
                         implicit_compiler_options={})
            config = dict(flags=flags)
            def language():
                return compiled_language(root, owner, manifest, build, compiler, config)
            self.assertEqual(language(), 'C')
            for override in ('/TP', '/Tpunit.c', '-Tpunit.c', '@flags.rsp', '/B1foreign.dll'):
                with self.subTest(override=override):
                    item['command'] = [*args[:-1], override, args[-1]]
                    with self.assertRaises(ValueError):
                        language()
                    config['flags'] = [*flags, override]
                    with self.assertRaises(ValueError):
                        language()
                    config['flags'] = flags
            item['command'] = [*args[:-1], windows_path(root/'decomp/other.c')]
            with self.assertRaises(ValueError):
                language()
            item['command'] = args
            build['implicit_compiler_options'] = {'_CL_': '/TP'}
            with self.assertRaises(ValueError):
                language()
            build['implicit_compiler_options'] = {}
            cpp = 'decomp/unit.cpp'
            (root/owner).rename(root/cpp)
            build['inputs'][cpp] = build['inputs'].pop(owner)
            build['objects'][cpp] = build['objects'].pop(owner)
            owner = cpp
            item['command'] = ['/TP' if arg == '/TC' else arg for arg in args[:-1]] + [windows_path(root/cpp)]
            self.assertEqual(language(), 'C++')

    def test_records_allows_renamed_symbol_with_baseline_symbol(self):
        from unittest import mock
        import port_behavior

        rva = 0x4bb90
        base_record = copy.deepcopy(records(ROOT)[rva])
        orig_symbol = base_record['symbol']
        spec = port_behavior.CONTRACTS[base_record['contract']]
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root/'tracking/behavior').mkdir(parents=True)
            (root/'tracking/baseline.jsonl').write_text(
                json.dumps(dict(rva=rva, symbol=orig_symbol)) + '\n'
            )
            for rel in (spec.runner, *spec.fixtures):
                dest = root/rel
                dest.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(ROOT/rel, dest)
            renamed = copy.deepcopy(base_record)
            renamed['symbol'] = 'Renamed_TestSymbol'
            renamed['baseline_symbol'] = orig_symbol
            beh_path = root/f'tracking/behavior/{hex(rva)}.json'
            beh_path.write_text(json.dumps(renamed))
            current = {rva: dict(source_path=renamed['owner'], symbol_name='Renamed_TestSymbol')}
            with mock.patch.object(port_behavior, 'load_modular_contracts', return_value={base_record['contract']: spec}), \
                 mock.patch.object(port_behavior, 'tracked_functions', return_value=current):
                loaded = records(root)
                self.assertEqual(loaded[rva]['symbol'], 'Renamed_TestSymbol')
                self.assertEqual(loaded[rva]['baseline_symbol'], orig_symbol)
                bad = copy.deepcopy(renamed)
                bad['baseline_symbol'] = 'Wrong_BaselineSymbol'
                beh_path.write_text(json.dumps(bad))
                with self.assertRaisesRegex(ValueError, 'Invalid behavioral verdict'):
                    records(root)
                missing = copy.deepcopy(renamed)
                missing.pop('baseline_symbol')
                beh_path.write_text(json.dumps(missing))
                with self.assertRaisesRegex(ValueError, 'Invalid behavioral verdict'):
                    records(root)

    def test_inherited_credit_allows_bijective_renames_only(self):
        from port_inventory import definition_digests, inherited_credit

        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root/'decomp/src').mkdir(parents=True)
            (root/'tracking').mkdir(parents=True)
            orig_src = 'int sub_00401000(int x) { return x + 1; }\n'
            orig_sha = definition_digests(orig_src)['sub_00401000']
            (root/'tracking/inherited_c.jsonl').write_text(
                json.dumps(dict(rva=0x1000, definition_sha256=orig_sha)) + '\n'
            )
            (root/'decomp/src/unit.c').write_text('int Unit_AddOne(int x) { return x + 1; }\n')
            rows = [dict(rva=0x1000, symbol='Unit_AddOne', owner='decomp/src/unit.c', form='c')]
            self.assertEqual(inherited_credit(root, rows), set())
            (root/'tracking/renames.json').write_text(json.dumps(dict(
                schema_version=1, symbols={'sub_00401000': 'Unit_AddOne'}, call_aliases={}
            )))
            self.assertEqual(inherited_credit(root, rows), {0x1000})
            # Any single-token logic edit must still lose inherited credit.
            (root/'decomp/src/unit.c').write_text('int Unit_AddOne(int x) { return x + 2; }\n')
            self.assertEqual(inherited_credit(root, rows), set())
            # Non-bijective rename targets must fail closed.
            (root/'tracking/renames.json').write_text(json.dumps(dict(
                schema_version=1, symbols={'sub_00401000': 'Same', 'sub_00402000': 'Same'}, call_aliases={}
            )))
            with self.assertRaisesRegex(ValueError, 'Non-bijective'):
                inherited_credit(root, rows)
