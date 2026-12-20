"""Unit tests for behavior-v2 compact proofs, incremental replay, COFF fallback, and pruning."""
import copy
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))

import port_behavior
from port_dedup import seal, verify_contents
from port_evidence import audit, read_receipt, verify_artifacts
from port_inventory import inherited_credit
import port_retention
import port_status
from port_records import encode


def _make_coff(symbol_name, code_bytes, relocs=()):
    """Build a minimal valid i386 COFF object with one isolated COMDAT code section."""
    # Section header: 40 bytes, COFF header: 20 bytes
    sec_off = 60
    rel_off = sec_off + len(code_bytes)
    sym_off = rel_off + len(relocs) * 10
    strings = bytearray(b'\x00\x00\x00\x00')

    def sym_name_field(name):
        raw = name.encode('ascii')
        if len(raw) <= 8:
            return raw.ljust(8, b'\0')
        off = len(strings)
        strings.extend(raw + b'\0')
        return struct.pack('<II', 0, off)

    sym_table = bytearray()
    sym_index = {}

    def add_sym(name, value, section, typ, storage):
        idx = len(sym_table) // 18
        sym_index[name] = idx
        sym_table.extend(sym_name_field(name) + struct.pack('<IhHBB', value, section, typ, storage, 0))
        return idx

    add_sym(symbol_name, 0, 1, 0x20, 2)
    rel_bytes = bytearray()
    for pos, rsym, kind in relocs:
        if rsym not in sym_index:
            add_sym(rsym, 0, 0, 0, 2)
        rel_bytes.extend(struct.pack('<IIH', pos, sym_index[rsym], kind))

    struct.pack_into('<I', strings, 0, len(strings))
    nsym = len(sym_table) // 18
    flags = 0x20 | 0x1000 | 0x600000  # CODE | COMDAT | align
    header = struct.pack('<HHIIIHH', 0x14c, 1, 0, sym_off, nsym, 0, 0)
    sec_hdr = b'.text\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, len(code_bytes), sec_off,
                                           rel_off if relocs else 0, 0, len(relocs), 0, flags)
    return bytes(header + sec_hdr + code_bytes + rel_bytes + sym_table + strings)


def _git(repo, *args):
    return subprocess.check_output(['git', '-C', str(repo), *args], text=True).strip()


class BehaviorV2ReceiptTests(unittest.TestCase):
    def _build_v2_fixture(self, base):
        proof_root = base/'build/port-proofs'/('a'*40)/'run-v2'
        prod_dir = proof_root/'build/matching/m1'
        link_dir = proof_root/'build/production-link/l1'
        prod_dir.mkdir(parents=True)
        link_dir.mkdir(parents=True)

        rec = copy.deepcopy(port_behavior.records(ROOT)[0x4b570])
        spec = port_behavior.CONTRACTS[rec['contract']]
        coff_sym = port_behavior.resolved_coff_symbol(spec, rec)
        obj_bytes = _make_coff(coff_sym, b'\x55\x8b\xec\x5d\xc3')
        obj_path = prod_dir/'lisa3d.obj'
        log_path = prod_dir/'lisa3d.log'
        obj_path.write_bytes(obj_bytes)
        log_path.write_text('ok\n')
        manifest_path = prod_dir/'build.json'
        manifest = dict(objects={
            rec['owner']: dict(
                object='build/matching/m1/lisa3d.obj',
                log='build/matching/m1/lisa3d.log',
                sha256=hashlib.sha256(obj_bytes).hexdigest(),
            )
        })
        manifest_path.write_text(json.dumps(manifest))

        inv_path = prod_dir/'port-inventory.json'
        inv_path.write_text('[]')
        image_path = link_dir/'Ign_win.exe'
        image_path.write_bytes(b'MZfake-image')
        link_path = link_dir/'result.json'
        link_doc = dict(
            image=str(Path('/scratch/m')/'build/production-link/l1/Ign_win.exe'),
            image_sha256=hashlib.sha256(image_path.read_bytes()).hexdigest(),
            artifact_hashes={
                str(Path('/scratch/m')/'build/production-link/l1/Ign_win.exe'):
                    hashlib.sha256(image_path.read_bytes()).hexdigest(),
            },
        )
        link_path.write_text(json.dumps(link_doc))
        link_sha = hashlib.sha256(link_path.read_bytes()).hexdigest()

        from matching_core import Coff
        fn_coff_sha = port_behavior.function_coff_digest(Coff(obj_bytes), coff_sym)
        fix_sha = port_behavior.contract_fixtures_digest(ROOT, spec)
        proof_entry = dict(
            rva=rec['rva'],
            contract=rec['contract'],
            symbol=rec['symbol'],
            owner=rec['owner'],
            frontend='C',
            reused=False,
            verified_in_tree='a'*40,
            elapsed_ms=123,
            function_coff_sha256=fn_coff_sha,
            fixtures_sha256=fix_sha,
            result_sha256='1'*64,
            cases=rec['review']['cases'],
            cases_sha256=rec['review']['cases_sha256'],
            mutation_detections=rec['review']['mutation_detections'],
            native_exit_codes=rec['review']['native_exit_codes'],
            native_images={'candidate': '2'*64, 'negative': '3'*64},
            production_link_sha256=link_sha,
        )
        receipt = dict(
            port_policy='behavior-v2',
            tree='a'*40,
            proof=str(proof_root),
            recorded_root='/scratch/m',
            production_link=str(link_path),
            production_manifest='build/matching/m1/build.json',
            production_manifest_sha256=hashlib.sha256(manifest_path.read_bytes()).hexdigest(),
            linked=link_doc['image_sha256'],
            original='0'*64,
            snapshot=hashlib.sha256(inv_path.read_bytes()).hexdigest(),
            inventory='build/matching/m1/port-inventory.json',
            inherited_c_rvas=[],
            behavioral_acceptances=1,
            replayed_contracts=1,
            reused_contracts=0,
            replayed_rvas=[rec['rva']],
            review_batch=[],
            behavioral_proofs=[proof_entry],
            replay_workers=1,
            pending_behavioral_rvas=[],
            cpp_migration_rvas=[],
            proof_layout='standard',
        )
        receipt['proof_contents'] = seal(receipt)
        return receipt, {rec['rva']: rec}, obj_path, proof_root

    def test_v2_seal_verify_and_coff_tamper_detection(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            receipt, accepted, obj_path, proof_root = self._build_v2_fixture(base)
            self.assertEqual(receipt['proof_contents']['shared_copies'], 0)
            port_behavior.verify_behavioral_proofs(receipt, accepted)
            art = verify_artifacts(receipt)
            self.assertEqual(art['production_objects'], 1)
            self.assertEqual(art['native_images'], 0)

            # Mutating function_coff_sha256 must fail verify_behavioral_proofs.
            bad = copy.deepcopy(receipt)
            bad['behavioral_proofs'][0]['function_coff_sha256'] = 'f'*64
            with self.assertRaisesRegex(ValueError, 'COFF function changed'):
                port_behavior.verify_behavioral_proofs(bad, accepted)

            # Re-sealing after modifying the object still catches COFF mismatch against proof entry.
            obj_bytes = _make_coff('_Lisa_FlattenDepthBuckets', b'\x55\x8b\xec\x90\x5d\xc3')
            obj_path.write_bytes(obj_bytes)
            with self.assertRaisesRegex(ValueError, 'contents changed'):
                verify_contents(receipt)

    def test_v2_incremental_read_receipt_and_audit(self):
        with tempfile.TemporaryDirectory() as tmp:
            base = Path(tmp)
            receipt, accepted, _, _ = self._build_v2_fixture(base)
            rec_path = base/'build/port-receipts'/('a'*40 + '.json')
            rec_path.parent.mkdir(parents=True)
            rec_path.write_text(json.dumps(receipt))
            loaded = read_receipt(rec_path)
            self.assertEqual(loaded['port_policy'], 'behavior-v2')
            fake_status = dict(qualification='verified', tree='a'*40)
            with patch.object(port_status, 'status', return_value=fake_status), \
                    patch('port_evidence.find_receipt', return_value=rec_path):
                rep = audit(base)
            self.assertEqual(rep['port_policy'], 'behavior-v2')
            self.assertEqual(rep['replayed_contracts'], 1)
            self.assertEqual(rep['reused_contracts'], 0)


class IncrementalReplayTests(unittest.TestCase):
    def _init_repo_with_v2_receipt(self, repo, *, rva, contract_id, owner, symbol, coff_bytes, fixture_text):
        _git(repo, 'init', '-b', 'master')
        _git(repo, 'config', 'user.email', 'test@example.invalid')
        _git(repo, 'config', 'user.name', 'Test')

        runner_rel = 'tests/fake/run.py'
        fix_rel = 'tests/fake/fix.py'
        (repo/runner_rel).parent.mkdir(parents=True, exist_ok=True)
        (repo/runner_rel).write_text(fixture_text)
        (repo/fix_rel).write_text('helper = 1\n')

        beh_rel = f'tracking/behavior/{hex(rva)}.json'
        (repo/beh_rel).parent.mkdir(parents=True, exist_ok=True)
        rec = dict(
            rva=rva, symbol=symbol, owner=owner, form='c', verdict='accepted',
            contract=contract_id, scope=['s'], exclusions=['e'],
            fixtures={
                runner_rel: hashlib.sha256((repo/runner_rel).read_bytes()).hexdigest(),
                fix_rel: hashlib.sha256((repo/fix_rel).read_bytes()).hexdigest(),
            },
            review=dict(
                cases=2, mutation_detections=1, cases_sha256='c'*64,
                native_exit_codes={'candidate': 0, 'negative': 42},
            ),
        )
        (repo/beh_rel).write_text(json.dumps(rec))
        _git(repo, 'add', '.')
        _git(repo, 'commit', '-m', 'init')
        parent_tree = _git(repo, 'rev-parse', 'HEAD^{tree}')

        spec = port_behavior.Contract(rva, '_' + symbol, runner_rel, (fix_rel,), Path('build/fake'), 42)
        proof_root = repo/'build/port-proofs'/parent_tree/'run-1'
        prod_dir = proof_root/'build/matching/m1'
        link_dir = proof_root/'build/production-link/l1'
        prod_dir.mkdir(parents=True)
        link_dir.mkdir(parents=True)
        obj_rel = 'build/matching/m1/unit.obj'
        (proof_root/obj_rel).write_bytes(coff_bytes)
        (proof_root/'build/matching/m1/unit.log').write_text('ok\n')
        mpath = prod_dir/'build.json'
        mpath.write_text(json.dumps(dict(objects={
            owner: dict(object=obj_rel, log='build/matching/m1/unit.log',
                        sha256=hashlib.sha256(coff_bytes).hexdigest())
        })))
        inv = prod_dir/'port-inventory.json'
        inv.write_text('[]')
        img = link_dir/'Ign_win.exe'
        img.write_bytes(b'MZfake')
        link_path = link_dir/'result.json'
        link_path.write_text(json.dumps(dict(image=str(img), image_sha256=hashlib.sha256(b'MZfake').hexdigest(),
                                             artifact_hashes={})))

        from matching_core import Coff
        fn_sha = port_behavior.function_coff_digest(Coff(coff_bytes), '_' + symbol)
        fix_sha = port_behavior.contract_fixtures_digest(repo, spec)
        proof_entry = dict(
            rva=rva, contract=contract_id, symbol=symbol, owner=owner, frontend='C',
            reused=False, verified_in_tree=parent_tree, elapsed_ms=50,
            function_coff_sha256=fn_sha, fixtures_sha256=fix_sha,
            result_sha256='1'*64, cases=2, cases_sha256='c'*64, mutation_detections=1,
            native_exit_codes={'candidate': 0, 'negative': 42},
            native_images={'candidate': '2'*64, 'negative': '3'*64},
            production_link_sha256=hashlib.sha256(link_path.read_bytes()).hexdigest(),
        )
        receipt = dict(
            port_policy='behavior-v2', tree=parent_tree, proof=str(proof_root),
            production_link=str(link_path),
            production_manifest='build/matching/m1/build.json',
            production_manifest_sha256=hashlib.sha256(mpath.read_bytes()).hexdigest(),
            linked=hashlib.sha256(b'MZfake').hexdigest(),
            original='0'*64,
            snapshot=hashlib.sha256(inv.read_bytes()).hexdigest(),
            inventory='build/matching/m1/port-inventory.json',
            behavioral_acceptances=1, review_batch=[],
            behavioral_proofs=[proof_entry], pending_behavioral_rvas=[],
            proof_layout='standard',
        )
        rec_path = repo/'build/port-receipts'/f'{parent_tree}.json'
        rec_path.parent.mkdir(parents=True)
        rec_path.write_text(json.dumps(receipt))
        return spec, {rva: rec}, mpath

    def test_reuses_unchanged_and_replays_on_coff_fixture_verdict_or_force(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td)/'repo'
            repo.mkdir()
            coff_a = _make_coff('_SampleFn', b'\x55\x8b\xec\x5d\xc3')
            coff_b = _make_coff('_SampleFn', b'\x55\x8b\xec\x90\x5d\xc3')
            spec, accepted, mpath = self._init_repo_with_v2_receipt(
                repo, rva=0x1000, contract_id='sample-v1', owner='decomp/src/unit.c',
                symbol='SampleFn', coff_bytes=coff_a, fixture_text='print(1)\n',
            )
            cur_dir = Path(td)/'cur'
            (cur_dir/'tests/fake').mkdir(parents=True)
            (cur_dir/'tests/fake/run.py').write_text('print(1)\n')
            (cur_dir/'tests/fake/fix.py').write_text('helper = 1\n')
            (cur_dir/'build/matching/m2').mkdir(parents=True)
            (cur_dir/'build/matching/m2/unit.obj').write_bytes(coff_a)
            cur_manifest = cur_dir/'build/matching/m2/build.json'
            cur_manifest.write_text(json.dumps(dict(objects={
                'decomp/src/unit.c': dict(object='build/matching/m2/unit.obj',
                                          sha256=hashlib.sha256(coff_a).hexdigest())
            })))

            with patch.dict(port_behavior.CONTRACTS, {'sample-v1': spec}, clear=False), \
                    patch.object(port_behavior, 'load_modular_contracts', return_value={'sample-v1': spec}):
                # 1. Identical COFF + fixtures -> reused
                to_replay, reused = port_behavior.plan_incremental_replays(
                    cur_dir, repo, 'b'*40, accepted, cur_manifest)
                self.assertEqual(to_replay, set())
                self.assertIn(0x1000, reused)
                self.assertTrue(reused[0x1000]['reused'])

                # 2. Changed COFF bytes -> replayed
                (cur_dir/'build/matching/m2/unit.obj').write_bytes(coff_b)
                cur_manifest.write_text(json.dumps(dict(objects={
                    'decomp/src/unit.c': dict(object='build/matching/m2/unit.obj',
                                              sha256=hashlib.sha256(coff_b).hexdigest())
                })))
                to_replay, reused = port_behavior.plan_incremental_replays(
                    cur_dir, repo, 'b'*40, accepted, cur_manifest)
                self.assertEqual(to_replay, {0x1000})
                self.assertEqual(reused, {})

                # Restore COFF, change fixture -> replayed
                (cur_dir/'build/matching/m2/unit.obj').write_bytes(coff_a)
                cur_manifest.write_text(json.dumps(dict(objects={
                    'decomp/src/unit.c': dict(object='build/matching/m2/unit.obj',
                                              sha256=hashlib.sha256(coff_a).hexdigest())
                })))
                (cur_dir/'tests/fake/run.py').write_text('print(2)\n')
                to_replay, _ = port_behavior.plan_incremental_replays(
                    cur_dir, repo, 'b'*40, accepted, cur_manifest)
                self.assertEqual(to_replay, {0x1000})

                # Restore fixture, mark verdict changed -> replayed
                (cur_dir/'tests/fake/run.py').write_text('print(1)\n')
                to_replay, _ = port_behavior.plan_incremental_replays(
                    cur_dir, repo, 'b'*40, accepted, cur_manifest, changed_verdict_rvas=[0x1000])
                self.assertEqual(to_replay, {0x1000})

                # Force full gate -> replayed
                with patch.dict(os.environ, {'RACING_FORCE_FULL_GATE': '1'}):
                    to_replay, _ = port_behavior.plan_incremental_replays(
                        cur_dir, repo, 'b'*40, accepted, cur_manifest)
                    self.assertEqual(to_replay, {0x1000})


class RecordsAndInheritedFallbackTests(unittest.TestCase):
    def test_records_relaxed_vs_strict_fixtures(self):
        rva = 0x4bb90
        base_record = copy.deepcopy(port_behavior.records(ROOT)[rva])
        spec = port_behavior.CONTRACTS[base_record['contract']]
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root/'tracking/behavior').mkdir(parents=True)
            (root/'tracking/baseline.jsonl').write_text(
                json.dumps(dict(rva=rva, symbol=base_record.get('baseline_symbol', base_record['symbol']))) + '\n')
            for rel in (spec.runner, *spec.fixtures):
                dst = root/rel
                dst.parent.mkdir(parents=True, exist_ok=True)
                dst.write_text('# edited fixture\n')
            (root/f'tracking/behavior/{hex(rva)}.json').write_text(json.dumps(base_record))
            current = {rva: dict(source_path=base_record['owner'], symbol_name=base_record['symbol'])}
            with patch.object(port_behavior, 'load_modular_contracts', return_value={base_record['contract']: spec}), \
                    patch.object(port_behavior, 'tracked_functions', return_value=current):
                loaded = port_behavior.records(root)
                self.assertIn(rva, loaded)
                with self.assertRaisesRegex(ValueError, 'Contract changed'):
                    port_behavior.records(root, strict_fixtures=True)

    def test_inherited_credit_coff_relocation_fallback(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root/'tracking').mkdir()
            (root/'decomp/src').mkdir(parents=True)
            (root/'decomp/matching.json').write_text(json.dumps({'global_symbols': {}}))
            (root/'decomp/src/u.c').write_text('int RenamedFn(void) { return 7; }\n')
            (root/'tracking/inherited_c.jsonl').write_text(
                json.dumps({'rva': 0x1000, 'definition_sha256': '0'*64}) + '\n')
            (root/'build/m').mkdir(parents=True)
            code = b'\xb8\x07\x00\x00\x00\xc3'
            obj = _make_coff('_RenamedFn', code)
            obj_path = root/'build/m/u.obj'
            obj_path.write_bytes(obj)
            manifest = root/'build/m/build.json'
            manifest.write_text(json.dumps({
                'objects': {'decomp/src/u.c': {'object': 'build/m/u.obj', 'sha256': hashlib.sha256(obj).hexdigest()}}
            }))
            rows = [dict(rva=0x1000, symbol='RenamedFn', owner='decomp/src/u.c', form='c', original_bytes=len(code))]
            funcs = [dict(rva=0x1000, symbol_name='RenamedFn', source_path='decomp/src/u.c',
                          code_ranges=[{'rva': 0x1000, 'byte_size': len(code)}])]
            sections = [{'rva': 0x1000, 'raw_offset': 0, 'raw_size': len(code)}]

            # Without manifest, renamed body gets no credit.
            self.assertEqual(inherited_credit(root, rows), set())

            # With matching COFF bytes, fallback grants credit.
            with patch('windows_tracking.load_target', return_value=({'image_base': '0x400000'}, code)), \
                    patch('windows_tracking.pe_inventory', return_value=(None, sections)):
                self.assertEqual(inherited_credit(root, rows, manifest_path=manifest, functions=funcs), {0x1000})
                # Different original bytes withhold credit.
                wrong = b'\xb8\x08\x00\x00\x00\xc3'
            with patch('windows_tracking.load_target', return_value=({'image_base': '0x400000'}, wrong)), \
                    patch('windows_tracking.pe_inventory', return_value=(None, sections)):
                self.assertEqual(inherited_credit(root, rows, manifest_path=manifest, functions=funcs), set())


class RetentionPruneTests(unittest.TestCase):
    def test_prune_protects_active_doc_review_and_play_paths(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            t_active = 'a'*40
            t_old = 'b'*40
            t_tag = 'c'*40
            t_reused = 'd'*40

            for t, r in ((t_active, 'run-1'), (t_old, 'run-2'), (t_tag, 'run-3')):
                d = root/'build/port-proofs'/t/r
                d.mkdir(parents=True)
                (d/'data.bin').write_bytes(b'x'*4096)

            receipts = root/'build/port-receipts'
            receipts.mkdir(parents=True)
            # Reused receipt for t_reused pointing at t_active's proof
            (receipts/f'{t_reused}.json').write_text(json.dumps(dict(
                port_policy='behavior-v2', tree=t_reused, proof_tree=t_active,
                proof=str(root/'build/port-proofs'/t_active/'run-1'),
                production_link=str(root/'build/port-proofs'/t_active/'run-1/link.json'),
            )))
            for t, r in ((t_tag, 'run-3'), (t_old, 'run-2')):
                p = root/'build/port-proofs'/t/r
                (receipts/f'{t}.json').write_text(json.dumps(dict(
                    port_policy='behavior-v1', tree=t, proof=str(p),
                    production_link=str(p/'link.json'),
                )))

            # Doc ref + transitive ref
            (root/'docs').mkdir()
            (root/'docs/note.md').write_text('See build/race-drive/pair.json\n')
            (root/'build/race-drive').mkdir(parents=True)
            (root/'build/race-drive/pair.json').write_text('{"trace":"build/extra/trace.txt"}')
            (root/'build/extra').mkdir(parents=True)
            (root/'build/extra/trace.txt').write_text('ok')

            # Review result JSON kept, sibling candidate/smoke.exe pruned
            (root/'tracking/behavior').mkdir(parents=True)
            (root/'tracking/behavior/0x1000.json').write_text(json.dumps(dict(
                review={'result': 'build/sample-c/u1/result.json'}
            )))
            (root/'build/sample-c/u1/candidate').mkdir(parents=True)
            (root/'build/sample-c/u1/result.json').write_text('{}')
            (root/'build/sample-c/u1/candidate/smoke.exe').write_bytes(b'MZ')
            (root/'build/sample-c/stale-u2').mkdir(parents=True)
            (root/'build/sample-c/stale-u2/result.json').write_text('{}')

            # Unreferenced top-level build dir & protected play dir
            (root/'build/matching/m1').mkdir(parents=True)
            (root/'build/matching/m1/a.obj').write_bytes(b'obj')
            (root/'build/play').mkdir(parents=True)
            (root/'build/play/save.gst').write_bytes(b'gst')

            with patch.object(port_retention, '_worktree_head_trees', return_value={root: t_reused}), \
                    patch.object(port_retention, '_tag_trees', return_value={t_tag}):
                rep = port_retention.prune(root)

            self.assertGreater(rep['removed_entries'], 0)
            self.assertTrue((root/'build/port-proofs'/t_active/'run-1').is_dir())
            self.assertTrue((root/'build/port-proofs'/t_tag/'run-3').is_dir())
            self.assertFalse((root/'build/port-proofs'/t_old/'run-2').exists())
            self.assertFalse((receipts/f'{t_old}.json').exists())
            self.assertTrue((root/'build/race-drive/pair.json').is_file())
            self.assertTrue((root/'build/extra/trace.txt').is_file())
            self.assertTrue((root/'build/sample-c/u1/result.json').is_file())
            self.assertFalse((root/'build/sample-c/u1/candidate').exists())
            self.assertFalse((root/'build/sample-c/stale-u2').exists())
            self.assertFalse((root/'build/matching').exists())
            self.assertTrue((root/'build/play/save.gst').is_file())


if __name__ == '__main__':
    unittest.main()
