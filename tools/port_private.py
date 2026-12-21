"""Verify the actual staged tree with authenticated inputs and rebuild the production image."""
import ast
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from port_records import ROOT, bootstrap, read_rows

_DOC_FILES = {'README.md', 'CHANGELOG.md', 'AUTHORS', 'LICENSE'}
_GATE_TOOL_SEEDS = (
    'workflow.py',
    'port_private.py',
    'port_check.py',
    'port_behavior.py',
    'port_compile.py',
    'port_link.py',
    'port_evidence.py',
    'port_dedup.py',
    'port_status.py',
    'port_batch.py',
    'port_records.py',
    'run_pinned_renderer.py',
)
_TOOL_PY_REF = re.compile(r'([A-Za-z0-9_]+)\.py\b')


def _imported_stems(source_bytes):
    """Return top-level imported module names from Python source, or None on syntax error."""
    try:
        tree = ast.parse(source_bytes)
    except SyntaxError:
        return None
    stems = set()
    for node in ast.walk(tree):
        if isinstance(node, ast.Import):
            for alias in node.names:
                stems.add(alias.name.split('.', 1)[0])
        elif isinstance(node, ast.ImportFrom) and node.module:
            stems.add(node.module.split('.', 1)[0])
    return stems


def _referenced_tools(path, raw, all_tool_stems):
    """Return tool stems referenced by import or '<name>.py' literal in raw bytes."""
    text = raw.decode('utf-8', errors='ignore')
    refs = {m.group(1) for m in _TOOL_PY_REF.finditer(text) if m.group(1) in all_tool_stems}
    if path.endswith('.py'):
        imported = _imported_stems(raw)
        if imported is None:
            return None  # Fail closed on unparseable Python in gate/tests.
        refs |= imported & all_tool_stems
    return refs


def tool_dependency_closure(root, revision=None):
    """Compute tools/*.py paths reachable from the build/verification gate and tests."""
    def list_files():
        if revision is None:
            return [p.relative_to(root).as_posix() for p in root.rglob('*')
                    if p.is_file() and '.git' not in p.parts]
        return subprocess.check_output(
            ['git', '-C', str(root), 'ls-tree', '-r', '--name-only', '-z', revision]
        ).decode().split('\0')[:-1]

    def read_file(rel):
        if revision is None:
            return (root / rel).read_bytes()
        return subprocess.check_output(['git', '-C', str(root), 'show', f'{revision}:{rel}'])

    files = list_files()
    tool_files = {f for f in files if f.startswith('tools/') and f.endswith('.py') and f.count('/') == 1}
    stem_to_path = {Path(f).stem: f for f in tool_files}
    all_stems = set(stem_to_path)

    # Seed from every gate tool, hook, CI workflow, test, tracking, and decomp file.
    seed_files = [
        f for f in files
        if f in {f'tools/{name}' for name in _GATE_TOOL_SEEDS}
        or f == '.githooks/pre-commit'
        or f.startswith(('.github/', 'tests/', 'tracking/', 'decomp/'))
    ]
    closure = {f for f in seed_files if f in tool_files}
    queue = list(seed_files)
    seen = set(queue)
    while queue:
        rel = queue.pop()
        if rel not in tool_files and not rel.endswith(('.py', '.sh', '.yml', '.yaml', '.json')):
            continue
        refs = _referenced_tools(rel, read_file(rel), all_stems)
        if refs is None:
            return set(tool_files)  # Fail closed.
        for stem in refs:
            target = stem_to_path[stem]
            closure.add(target)
            if target not in seen:
                seen.add(target)
                queue.append(target)
    return closure


def non_decomp_paths(root, parent_rev, tree, copy):
    """Return changed paths if every change is provably outside decomp/build/gate, else None."""
    if os.environ.get('RACING_FORCE_FULL_GATE') == '1':
        return None
    raw = subprocess.check_output(
        ['git', '-C', str(root), 'diff', '--no-renames', '--name-only', '-z', parent_rev, tree]
    )
    changed = [p for p in raw.decode().split('\0') if p]
    if not changed:
        return []
    # Quick check before scanning closures: only docs and top-level tools/*.py can ever skip.
    candidate_tools = []
    for rel in changed:
        if rel.startswith(('docs/', 'port/')) or rel in _DOC_FILES:
            continue
        if rel.startswith('tools/') and rel.endswith('.py') and rel.count('/') == 1:
            candidate_tools.append(rel)
            continue
        return None
    if candidate_tools:
        # Union HEAD and staged-tree closures so removing an import cannot bypass verification.
        closure = tool_dependency_closure(root, parent_rev) | tool_dependency_closure(copy, None)
        if any(rel in closure for rel in candidate_tools):
            return None
    return changed


def _fast_qualify(root, tree, parent_rev, parent_tree, changed, copy, staged_paths, git):
    """Publish a receipt reusing HEAD's verified proof when only non-decomp files changed."""
    from port_behavior import records, verify_behavioral_proofs
    from port_check import check
    from port_evidence import BEHAVIOR_POLICIES, find_receipt, read_receipt

    receipt_path = find_receipt(root, parent_tree)
    if receipt_path is None:
        return False
    raw_parent = json.loads(receipt_path.read_bytes())
    parent_receipt = read_receipt(receipt_path)
    if (parent_receipt.get('port_policy') not in BEHAVIOR_POLICIES
            or parent_receipt.get('tree') != parent_tree
            or parent_receipt.get('pending_behavioral_rvas')):
        return False
    dashboard = receipt_path.with_suffix('.html')
    if not dashboard.is_file():
        return False

    print(f'Non-decomp change only ({len(changed)} file(s)); reusing verified proof from {parent_tree[:12]}',
          flush=True)
    for rel in changed:
        print(f'  {rel}', flush=True)

    prev_handoff = os.environ.get('IGNITION_HANDOFF_REPO')
    os.environ['IGNITION_HANDOFF_REPO'] = str(root)
    try:
        check(copy, staged_paths)
        subprocess.run([sys.executable, '-m', 'unittest', 'discover', '-s', 'tests', '-p', 'test_port_*.py'],
                       cwd=copy, env=os.environ, check=True)
    finally:
        if prev_handoff is None:
            os.environ.pop('IGNITION_HANDOFF_REPO', None)
        else:
            os.environ['IGNITION_HANDOFF_REPO'] = prev_handoff
    accepted = records(copy)
    verify_behavioral_proofs(parent_receipt, accepted, verify_proof_tree=False)

    current = subprocess.run([*git, 'rev-parse', '--verify', '-q', 'HEAD'], capture_output=True)
    if current.returncode != 0 or current.stdout.decode().strip() != parent_rev:
        raise ValueError('HEAD changed during fast qualification')
    if subprocess.check_output([*git, 'write-tree']).decode().strip() != tree:
        raise ValueError('Index changed during fast qualification')

    receipt = dict(raw_parent)
    receipt['tree'] = tree
    receipt['proof_tree'] = raw_parent.get('proof_tree', parent_tree)
    receipt['reused_from_tree'] = parent_tree
    receipt['fast_non_decomp_paths'] = changed
    path = publish(root / 'build/port-receipts', tree, receipt, dashboard)
    print(f'Fast receipt (reused proof {receipt["proof_tree"][:12]}): {path}')
    return True


def publish(destination, tree, receipt, dashboard):
    """Keep the previous receipt and dashboard when rechecking the same tree."""
    from matching_build import write_json
    destination.mkdir(exist_ok=True, parents=True)
    current = destination/f'{tree}.json'
    html = current.with_suffix('.html')
    if current.exists() or html.exists():
        history = destination/'history'
        history.mkdir(exist_ok=True)
        previous = Path(tempfile.mkdtemp(dir=history, prefix='receipt-'))
        for path in (current, html):
            if path.exists():
                saved = previous/path.name
                shutil.copyfile(path, saved)
                if saved.read_bytes() != path.read_bytes():
                    raise ValueError('Previous qualification copy failed verification')
    with tempfile.TemporaryDirectory(dir=destination) as tmp:
        write_json(Path(tmp)/current.name, receipt)
        shutil.copyfile(dashboard, Path(tmp)/html.name)
        (Path(tmp)/html.name).replace(html)
        (Path(tmp)/current.name).replace(current)
    return current


def _copy_compact_proof(source_root, recorded_root, proof_root, raw_receipt):
    """Copy only the production manifest, objects, logs, inventory, and link products."""
    rels = {
        Path(raw_receipt['inventory']),
        Path(raw_receipt['production_manifest']),
        Path(raw_receipt['production_link']).relative_to(recorded_root),
    }
    manifest = json.loads((source_root / raw_receipt['production_manifest']).read_bytes())
    for item in manifest['objects'].values():
        rels.add(Path(item['object']))
        rels.add(Path(item['log']))
    abi = manifest.get('runtime_abi')
    if abi is not None:
        rels.add(Path(abi['object']))
        rels.add(Path(abi['log']))
    link_rel = Path(raw_receipt['production_link']).relative_to(recorded_root)
    link = json.loads((source_root / link_rel).read_bytes())
    for name in link['artifact_hashes']:
        path = Path(name)
        if path.is_relative_to(recorded_root):
            rels.add(path.relative_to(recorded_root))
    for rel in sorted(rels):
        if rel.is_absolute() or '..' in rel.parts:
            raise ValueError(f'Proof artifact outside root: {rel}')
        src = source_root / rel
        if src.is_symlink() or not src.is_file():
            raise ValueError(f'Missing or symlinked proof artifact: {src}')
        dst = proof_root / rel
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, dst)


def staged(root):
    from port_dedup import seal
    from port_behavior import records, verify_behavioral_proofs
    from port_evidence import proof_layout, proof_parent, relocate, verify_artifacts
    git = ['git','-C',str(root)]
    tree = subprocess.check_output([*git,'write-tree']).decode().strip()
    parent = subprocess.run([*git,'rev-parse','--verify','-q','HEAD'],capture_output=True)
    if parent.returncode == 0:
        from port_check import preserve
        preserve(root, parent.stdout.decode().strip(), tree)
    elif parent.returncode != 1:
        parent.check_returncode()
    scratch_env = os.environ.get('RACING_BUILD_SCRATCH')
    tmp_parent = scratch_env if scratch_env and Path(scratch_env).is_dir() else None
    with tempfile.TemporaryDirectory(dir=tmp_parent, prefix='port-index-') as tmp:
        copy = Path(tmp)
        subprocess.run([*git,'checkout-index','--all','--prefix='+tmp+'/'], check=True)
        names = subprocess.check_output([*git,'ls-tree','-r','--name-only','-z',tree])
        (copy/'staged-paths').write_bytes(names)
        if parent.returncode == 0:
            parent_rev = parent.stdout.decode().strip()
            parent_tree = subprocess.check_output([*git, 'rev-parse', f'{parent_rev}^{{tree}}']).decode().strip()
            changed = non_decomp_paths(root, parent_rev, tree, copy)
            if changed is not None:
                staged_paths = names.decode().split('\0')[:-1]
                if _fast_qualify(root, tree, parent_rev, parent_tree, changed, copy, staged_paths, git):
                    return
        name = json.loads((copy/'decomp/target.json').read_bytes())['binary']
        source = Path(os.environ.get('IGNITION_ORIGINAL', root/name))
        (copy/name).parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(source,copy/name)
        env = os.environ | {'IGNITION_VC42':str(Path(os.environ.get('IGNITION_VC42',root.parent/'toolchain/msvc420')).resolve())}
        command = [sys.executable,'tools/port_private.py','verify',tree,
                   'import' if parent.returncode else 'preserve',str(root)]
        layout = proof_layout(root)
        directory = proof_parent(root, tree, layout)
        if tmp_parent is not None and sys.platform.startswith('linux') and shutil.which('bwrap'):
            # Run completely in disposable scratch via a short mount path so failed runs leave no proof dirs.
            env['IGNITION_HANDOFF_REPO'] = str(root)
            mount_base = Path(tmp_parent).resolve()
            if mount_base.name == 'work':
                mount_base = mount_base.parent
            mount = mount_base/'m'
            mount.mkdir(exist_ok=True)
            try:
                command = ['bwrap','--die-with-parent','--bind','/','/','--dev-bind','/dev','/dev',
                           '--bind',str(copy),str(mount),'--chdir',str(mount),'--',*command]
                subprocess.run(command,cwd=copy,env=env,check=True)
            finally:
                try:
                    mount.rmdir()
                except OSError:
                    pass
        else:
            env['IGNITION_HANDOFF_REPO'] = str(root)
            subprocess.run(command,cwd=copy,env=env,check=True)
        # Only create and populate the durable compact proof directory after verification succeeds.
        raw_receipt = json.loads((copy/'qualified.json').read_bytes())
        recorded_root = Path(raw_receipt['proof'])
        directory.mkdir(exist_ok=True, parents=True)
        proof = Path(tempfile.mkdtemp(dir=directory, prefix='run-'))
        _copy_compact_proof(copy, recorded_root, proof, raw_receipt)
        receipt = relocate(raw_receipt, proof)
        receipt['proof_layout'] = layout
        accepted = records(copy)
        verify_behavioral_proofs(receipt, accepted)
        verify_artifacts(receipt)
        receipt['proof_contents'] = seal(receipt)
        print('Verified compact proof storage:', receipt['proof_contents'], flush=True)
        verify_behavioral_proofs(receipt, accepted)
        verify_artifacts(receipt)
        current = subprocess.run([*git, 'rev-parse', '--verify', '-q', 'HEAD'], capture_output=True)
        if (current.returncode, current.stdout) != (parent.returncode, parent.stdout):
            raise ValueError('HEAD changed during qualification')
        if subprocess.check_output([*git,'write-tree']).decode().strip() != tree:
            raise ValueError('Index changed during qualification')
        path = publish(root/'build/port-receipts', tree, receipt, copy/'qualified.html')
        print(f'Receipt: {path}')


def verify(tree, mode, repo):
    from port_behavior import (MAX_REPLAY_WORKERS, compiled_language, cpp_owners,
                               default_replay_workers, plan_incremental_replays, records,
                               replay_contracts, replay_costs, require_promotion, sha)
    from port_batch import changed_records, check_members
    from matching_build import toolchain, write_json
    from port_compile import compile_units_parallel
    from port_check import check
    from port_doctor import prerequisites
    from port_inventory import inherited_credit, pending_reviews, source_rows
    from port_link import link_port
    from source_forms import enforce_c_first, revision_forms
    from windows_tracking import inventory, load_target
    from module_ownership import validate
    from source_audit import definitions
    prerequisites(ROOT, ROOT/json.loads((ROOT/'decomp/target.json').read_bytes())['binary'])
    workers = default_replay_workers()
    if not 1 <= workers <= MAX_REPLAY_WORKERS:
        raise ValueError(f'Use 1 to {MAX_REPLAY_WORKERS} replay workers')
    check(ROOT,(ROOT/'staged-paths').read_bytes().decode().split('\0')[:-1])
    subprocess.run([sys.executable,'-m','unittest','discover','-s','tests','-p','test_port_*.py'],
                   cwd=ROOT,check=True)
    bootstrap(ROOT)
    funcs = inventory(ROOT)
    validate(ROOT,funcs,lambda text:{d['symbol']:d for d in definitions(text)})
    target, _ = load_target(ROOT)
    baseline = read_rows(ROOT/'tracking/baseline.jsonl')
    active = [f for f in funcs if f['analysis_stage'] == 'reconstructed']
    rows = source_rows(ROOT, active)
    if {r['rva'] for r in rows} != {r['rva'] for r in baseline}:
        raise ValueError('Port inventory lost or gained an in-scope function')
    current_forms = {r['rva']: {'form': r['form']} for r in rows}
    if mode != 'import':
        names = subprocess.check_output(['git','ls-tree','-r','--name-only','HEAD','--',
                                         'tracking/records/functions'], cwd=repo, text=True).splitlines()
        previous = [json.loads(line) for name in names for line in subprocess.check_output(
            ['git','show','HEAD:'+name], cwd=repo).splitlines()]
        before = revision_forms(repo, 'HEAD', [f for f in previous if f['rva'] in current_forms])
        enforce_c_first(before, current_forms)
    accepted = records(ROOT)
    changes = changed_records(repo, tree, accepted, initial=mode == 'import')
    if os.environ.get('RACING_PORT_BATCH') is not None:
        check_members(changes, os.environ['RACING_PORT_BATCH'])
    manifest = compile_units_parallel(ROOT, sorted({r['owner'] for r in rows}), workers=workers)
    build = json.loads(manifest.read_bytes())
    compiler = toolchain(ROOT)
    config = json.loads((ROOT/'decomp/matching.json').read_bytes())
    languages = {source: compiled_language(ROOT, source, manifest, build, compiler, config)
                 for source in build['objects']}
    current_cpp = {f['rva']: f['source_path'] for f in active if f['source_path'] in languages
                   and languages[f['source_path']] == 'C++'}
    allowed_cpp = {r['rva'] for r in baseline if Path(r['owner']).suffix == '.cpp'}
    if mode != 'import' and current_cpp:
        parent = subprocess.run(['git','grep','-h','-F','.cpp"', 'HEAD','--','tracking/records/functions'],
                                cwd=repo,capture_output=True,check=False)
        if parent.returncode not in (0, 1):
            parent.check_returncode()
        parent_cpp = [json.loads(line) for line in parent.stdout.splitlines()]
        allowed_cpp &= cpp_owners({r['rva']: r for r in parent_cpp}).keys()
    if set(current_cpp) - allowed_cpp:
        raise ValueError('New or previously migrated functions compiled as C++')
    result = link_port(ROOT, manifest)
    linked = json.loads(result.read_bytes())
    if records(ROOT) != accepted:
        raise ValueError('Behavioral ledger changed during production build')
    changed_rvas = [item['rva'] for item in changes]
    to_replay, reused_proofs = plan_incremental_replays(
        ROOT, repo, tree, accepted, manifest,
        changed_verdict_rvas=changed_rvas, force_full=(mode == 'import'))
    print(f'Incremental replay plan: {len(to_replay)} to replay, {len(reused_proofs)} reused '
          f'(out of {len(accepted)} contracts)', flush=True)
    if to_replay:
        costs = replay_costs(repo) if workers > 1 and mode != 'import' else {}
        selected = {rva: accepted[rva] for rva in accepted if rva in to_replay}
        fresh = replay_contracts(ROOT, selected, manifest, result, workers=workers, costs=costs,
                                 compact=True, verified_tree=tree)
        fresh_by_rva = {p['rva']: p for p in fresh}
    else:
        fresh_by_rva = {}
    proofs = [fresh_by_rva[rva] if rva in fresh_by_rva else reused_proofs[rva] for rva in accepted]
    inherited = inherited_credit(ROOT, rows, manifest_path=manifest, functions=funcs)
    pending = pending_reviews(baseline, rows, inherited, accepted)
    inventory_file = manifest.with_name('port-inventory.json')
    write_json(inventory_file, rows)
    receipt = dict(port_policy='behavior-v2', tree=tree, proof=str(ROOT), production_link=str(result),
                   production_manifest=manifest.relative_to(ROOT).as_posix(),
                   production_manifest_sha256=sha(manifest),
                   linked=linked['image_sha256'], original=target['sha256'].lower(),
                   snapshot=sha(inventory_file), inventory=inventory_file.relative_to(ROOT).as_posix(),
                   inherited_c_rvas=sorted(inherited), behavioral_acceptances=len(proofs),
                   replayed_contracts=len(to_replay), reused_contracts=len(reused_proofs),
                   replayed_rvas=sorted(to_replay),
                   review_batch=changed_rvas,
                   behavioral_proofs=proofs, replay_workers=min(workers, len(to_replay)) if to_replay else 0,
                   pending_behavioral_rvas=pending, cpp_migration_rvas=sorted(current_cpp))
    branch = subprocess.run(['git','symbolic-ref','-q','--short','HEAD'],cwd=repo,
                            capture_output=True,text=True)
    if branch.stdout.strip() == 'master':
        require_promotion(receipt, tree, accepted)
    from port_status import port_progress, write_dashboard
    summary, functions = port_progress(rows, {r['rva']:r['owner'] for r in rows}, receipt, accepted)
    write_dashboard(ROOT/'qualified.html', tree, summary, functions)
    write_json(ROOT/'qualified.json', receipt)
    print(f"Qualified {summary['verified_pure_c']} pure C functions.")


if __name__ == '__main__':
    if sys.argv[1:] == ['staged']:
        staged(ROOT)
    else:
        _, _, tree, mode, repo = sys.argv
        verify(tree,mode,Path(repo))
