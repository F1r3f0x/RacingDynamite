"""Unit tests for workflow scaling, compression, dedup, parallel build, and v2 harness."""
import gzip
import hashlib
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
sys.path.insert(0, str(ROOT/'tests'))

from memory_digest import memory_digest
import port_behavior
from port_check import budget_report, check_files
from port_compile import compile_units_parallel
from port_dedup import seal, snapshot, verify_contents
from port_evidence import compress_auxiliary_outputs, verify_auxiliary_outputs
from port_harness_v2 import RegionDigest, ReusableEmulator, add_scoped_code_hooks
import port_retention
import port_smoke
import port_status
import workspace_storage


class AuxiliaryCompressionTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.run_dir = self.root/'build/sample/run1'
        (self.run_dir/'candidate').mkdir(parents=True)
        (self.run_dir/'negative').mkdir(parents=True)
        (self.run_dir/'result.json').write_text('{"ok":true}')
        self.mc = self.run_dir/'model-cases.json'
        self.mc_data = (json.dumps([{'case': i, 'data': 'x' * 50} for i in range(200)]) + '\n').encode()
        self.mc.write_bytes(self.mc_data)
        self.map_file = self.run_dir/'candidate/smoke.map'
        self.map_data = (' 0001:00000000 _main 00401000 f driver.obj\n' * 300).encode()
        self.map_file.write_bytes(self.map_data)

    def test_compress_and_verify_auxiliary_outputs_round_trip(self):
        entries = compress_auxiliary_outputs(self.root, self.run_dir)
        self.assertEqual(len(entries), 2)
        self.assertFalse(self.mc.exists())
        self.assertFalse(self.map_file.exists())
        self.assertTrue((self.run_dir/'model-cases.json.gz').is_file())
        self.assertTrue((self.run_dir/'candidate/smoke.map.gz').is_file())
        proof = dict(result='build/sample/run1/result.json', compressed_aux=entries)
        self.assertEqual(verify_auxiliary_outputs(self.root, proof), entries)
        # Tampering fails closed
        gz = self.run_dir/'model-cases.json.gz'
        gz.write_bytes(gzip.compress(b'corrupted'))
        with self.assertRaisesRegex(ValueError, 'evidence changed'):
            verify_auxiliary_outputs(self.root, proof)

    def test_compress_rejects_symlink_and_hardlink(self):
        outside = self.root/'outside.json'
        outside.write_bytes(self.mc_data)
        extra = self.run_dir/'cases.json'
        os.link(outside, extra)
        with self.assertRaisesRegex(ValueError, 'fresh local auxiliary'):
            compress_auxiliary_outputs(self.root, self.run_dir)


class WidenedDedupTests(unittest.TestCase):
    def test_seal_shares_across_all_variants_and_bound_owner_copies(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)/'proof'
            vendor = root/'production'
            vendor.mkdir(parents=True)
            prod = vendor/'shared.obj'
            prod.write_bytes(b'shared-prod' * 100)
            link = root/'link.json'
            link.write_text(json.dumps(dict(
                image=str(vendor/'game.exe'),
                artifact_hashes={str(prod): port_behavior.sha(prod)},
            )))
            # Independent compiler manifest object
            comp_dir = root/'build/matching/m1'
            comp_dir.mkdir(parents=True)
            owner_obj = comp_dir/'race.obj'
            owner_raw = b'owner-coff-bytes' * 80
            owner_obj.write_bytes(owner_raw)
            manifest = comp_dir/'build.json'
            manifest.write_text(json.dumps(dict(
                objects={'decomp/src/race.c': dict(object='build/matching/m1/race.obj',
                                                   sha256=port_behavior.sha(owner_obj))}
            )))
            bound_owner_bytes = b'bound-owner-coff' * 80

            proofs = []
            for run_name in ('r1', 'r2'):
                rdir = root/'build/c'/run_name
                for variant in ('candidate', 'negative', 'spill'):
                    vdir = rdir/variant
                    vdir.mkdir(parents=True)
                    shutil.copyfile(prod, vdir/'shared.obj')
                    (vdir/'driver.obj').write_bytes(f'{run_name}-{variant}'.encode())
                    if variant == 'candidate':
                        (vdir/'race.obj').write_bytes(bound_owner_bytes)
                    elif variant == 'negative':
                        (vdir/'race.obj').write_bytes(b'mutated-race-obj')
                (rdir/'result.json').write_text('{}')
                proofs.append(dict(
                    result=f'build/c/{run_name}/result.json',
                    compiler_manifests={'build/matching/m1/build.json': port_behavior.sha(manifest)},
                ))

            receipt = dict(proof=str(root), production_link=str(link), behavioral_proofs=proofs)
            with patch('vendor_runtime.rename_imports', side_effect=lambda raw, aliases=None: (bound_owner_bytes, {})):
                before = snapshot(root)
                receipt['proof_contents'] = seal(receipt)
                self.assertEqual(snapshot(root), before)
                verify_contents(receipt)
            # 6 prod copies -> 5 shared + 2 candidate/race.obj -> 1 shared = 6 shared copies
            self.assertEqual(receipt['proof_contents']['shared_copies'], 6)
            self.assertTrue((root/'build/c/r1/spill/shared.obj').samefile(root/'build/c/r2/candidate/shared.obj'))
            self.assertTrue((root/'build/c/r1/candidate/race.obj').samefile(root/'build/c/r2/candidate/race.obj'))
            self.assertFalse((root/'build/c/r1/candidate/race.obj').samefile(owner_obj))
            self.assertEqual(owner_obj.stat().st_nlink, 1)


class TieredStorageGuardTests(unittest.TestCase):
    def test_full_interval_scales_with_headroom(self):
        limit = workspace_storage.LIMIT_BYTES - workspace_storage.HEADROOM_BYTES
        self.assertEqual(workspace_storage.full_interval({'allocated_bytes': limit - 25_000_000_000}), 120.0)
        self.assertEqual(workspace_storage.full_interval({'allocated_bytes': limit - 10_000_000_000}), 45.0)
        self.assertEqual(workspace_storage.full_interval({'allocated_bytes': limit - 1_000_000_000}), 10.0)

    def test_run_guarded_polls_scratch_between_full_scans(self):
        with tempfile.TemporaryDirectory() as tmp:
            ws = Path(tmp)/'ws'
            sc = Path(tmp)/'scratch'
            ws.mkdir()
            sc.mkdir()
            limit = workspace_storage.LIMIT_BYTES - workspace_storage.HEADROOM_BYTES
            full_rep = {'allocated_bytes': limit - 50_000_000_000, 'roots': {str(ws): limit - 50_000_000_000, str(sc): 1000}}
            with patch.object(workspace_storage, 'MONITOR_SECONDS', 0.05), \
                    patch.object(workspace_storage, 'full_interval', return_value=60.0), \
                    patch.object(workspace_storage, 'check_storage', return_value=full_rep) as full_chk, \
                    patch.object(workspace_storage, 'measure', return_value={'allocated_bytes': 2000}) as meas:
                rc = workspace_storage.run_guarded(
                    [sys.executable, '-c', 'import time; time.sleep(0.22)'],
                    os.environ.copy(), ws, sc,
                )
            self.assertEqual(rc, 0)
            self.assertEqual(full_chk.call_count, 1)
            self.assertGreaterEqual(meas.call_count, 1)


class ModularContractsAndFastStatusTests(unittest.TestCase):
    def test_load_modular_contracts_merges_and_rejects_collisions(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            cdir = root/'tracking/contracts'
            cdir.mkdir(parents=True)
            (cdir/'sample.json').write_text(json.dumps({
                'sample-v2': {
                    'rva': '0x1234',
                    'coff_symbol': '_SampleFn',
                    'runner': 'tests/sample/run.py',
                    'fixtures': ['tools/port_harness_v2.py'],
                    'evidence_dir': 'build/sample-v2',
                    'negative_exit': 181,
                }
            }))
            merged = port_behavior.load_modular_contracts(root, base={})
            self.assertIn('sample-v2', merged)
            self.assertEqual(merged['sample-v2'].rva, 0x1234)
            (cdir/'dup.json').write_text(json.dumps({
                'sample-v2-dup': {
                    'rva': '0x1234',
                    'coff_symbol': '_OtherFn',
                    'runner': 'tests/other/run.py',
                    'fixtures': [],
                    'evidence_dir': 'build/other-v2',
                    'negative_exit': 181,
                }
            }))
            with self.assertRaisesRegex(ValueError, 'Colliding'):
                port_behavior.load_modular_contracts(root, base={})

    def test_fast_status_and_budget_report(self):
        # The hook runs this suite in a staged copy nested under build/
        # or in launcher scratch. Git pathspecs for HEAD need the checkout
        # root, while the budget must measure the files in the staged copy.
        repo = Path(os.environ.get('IGNITION_HANDOFF_REPO', ROOT))
        repo = Path(subprocess.check_output(
            ['git', 'rev-parse', '--show-toplevel'], cwd=repo, text=True).strip())
        res = port_status.status(repo, fast=True)
        self.assertEqual(res['qualification'], 'verified')
        self.assertFalse(res['proof_contents_checked'])
        self.assertIn('fast', res['basis'])
        staged = ROOT/'staged-paths'
        paths = staged.read_bytes() if staged.is_file() else subprocess.check_output(
            ['git', '--no-optional-locks', 'ls-files', '-z'], cwd=repo)
        names = paths.decode().split('\0')[:-1]
        rep = budget_report(ROOT, names)
        self.assertGreater(rep['project_bytes'], 0)
        self.assertGreater(rep['fixture_bytes'], 0)
        self.assertIn('unreferenced_test_files', rep)


class HarnessV2Tests(unittest.TestCase):
    def test_region_digest_matches_memory_digest_and_reusable_resets(self):
        base = 0x400000
        image = bytes((i * 17 + 3) & 0xff for i in range(300_000))
        ram_addr = 0x760000
        ram_init = b'\xa5' * 16384
        emu = ReusableEmulator(base, image, extra_regions=[(ram_addr, ram_init, 7)])
        rd_base = emu.track_digest(base, image)
        rd_ram = emu.track_digest(ram_addr, ram_init)

        # Clean hash equals memory_digest
        self.assertEqual(rd_base.hexdigest(emu.uc), memory_digest(emu.uc, base, len(image)))
        self.assertEqual(rd_ram.hexdigest(emu.uc), memory_digest(emu.uc, ram_addr, len(ram_init)))

        # Write across block boundary (131072) and inside RAM
        emu.write(base + 131070, b'\x11\x22\x33\x44\x55\x66')
        emu.write(ram_addr + 5000, b'\xde\xad\xbe\xef')
        self.assertEqual(rd_base.hexdigest(emu.uc), memory_digest(emu.uc, base, len(image)))
        self.assertEqual(rd_ram.hexdigest(emu.uc), memory_digest(emu.uc, ram_addr, len(ram_init)))

        # Reset restores dirty pages cleanly
        emu.reset()
        self.assertEqual(rd_base.hexdigest(emu.uc), memory_digest(emu.uc, base, len(image)))
        self.assertEqual(rd_ram.hexdigest(emu.uc), memory_digest(emu.uc, ram_addr, len(ram_init)))
        self.assertEqual(bytes(emu.uc.mem_read(ram_addr + 5000, 4)), b'\xa5\xa5\xa5\xa5')

    def test_scoped_code_hooks_fire_only_at_target_addresses(self):
        base = 0x400000
        # NOP; NOP; INC EAX; NOP; RET
        code = b'\x90\x90\x40\x90\xc3'
        emu = ReusableEmulator(base, code)
        emu.write(emu.stack_addr, b'\x00\x00\x92\x00')  # return to DEFAULT_STOP = 0x920000
        hits = []
        handles = add_scoped_code_hooks(emu.uc, {base + 2: lambda uc, addr, sz, _: hits.append(addr)})
        emu.uc.emu_start(base, 0x920000, count=20)
        for h in handles:
            emu.uc.hook_del(h)
        self.assertEqual(hits, [base + 2])


class CompileAndRetentionAndSmokeTests(unittest.TestCase):
    def test_parallel_compile_rejects_duplicate_stem_before_building(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for rel in ('decomp/target.json', 'decomp/matching.json', 'decomp/toolchain.lock.json'):
                (root/rel).parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(ROOT/rel, root/rel)
            for p in ('decomp/a/foo.c', 'decomp/b/foo.c'):
                (root/p).parent.mkdir(parents=True, exist_ok=True)
                (root/p).write_text('int f(void) { return 0; }\n')
            with patch('port_compile.toolchain', return_value=root/'vc'), \
                    patch('windows_tracking.load_target', return_value=({}, b'')), \
                    patch('port_compile.processor_options', return_value={}):
                with self.assertRaisesRegex(ValueError, 'Duplicate'):
                    compile_units_parallel(root, ['decomp/a/foo.c', 'decomp/b/foo.c'], workers=2)

    def test_retention_classification_is_read_only(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            tree_a = 'a' * 40
            tree_b = 'b' * 40
            for t, r in ((tree_a, 'run-1'), (tree_b, 'run-2'), (tree_b, 'run-3')):
                p = root/'build/port-proofs'/t/r
                p.mkdir(parents=True)
                (p/'data.bin').write_bytes(b'x' * 4096)
            receipts = root/'build/port-receipts'
            receipts.mkdir(parents=True)
            for t, r in ((tree_a, 'run-1'), (tree_b, 'run-2')):
                p = root/'build/port-proofs'/t/r
                (receipts/f'{t}.json').write_text(json.dumps(dict(
                    port_policy='behavior-v1', tree=t, proof=str(p), production_link=str(p/'link.json'),
                )))
            with patch('port_retention._worktree_head_trees', return_value={root: tree_a}):
                rep = port_retention.analyze(root)
            cats = {(e['tree'], e['run']): e['category'] for e in rep['runs']}
            self.assertEqual(cats[(tree_a, 'run-1')], 'active_head')
            self.assertEqual(cats[(tree_b, 'run-2')], 'historical_receipt_only')
            self.assertEqual(cats[(tree_b, 'run-3')], 'orphan_run')

    def test_smoke_process_lineage_and_xrandr_parse(self):
        lin = port_smoke.process_lineage()
        self.assertTrue(len(lin) >= 1 and lin[0]['pid'] == os.getpid())
        sample = 'Screen 0: minimum 320x200\n   1024x768      60.00 \n   320x200       60.00* \n'
        with patch('port_smoke.subprocess.check_output', return_value=sample):
            self.assertEqual(port_smoke.query_active_mode(':99'), '320x200')


if __name__ == '__main__':
    unittest.main()
