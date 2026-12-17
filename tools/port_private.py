"""Verify the actual staged tree with authenticated inputs and rebuild the production image."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from port_records import ROOT, bootstrap, read_rows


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
    with tempfile.TemporaryDirectory(prefix='port-index-') as tmp:
        copy = Path(tmp)
        subprocess.run([*git,'checkout-index','--all','--prefix='+tmp+'/'], check=True)
        names = subprocess.check_output([*git,'ls-tree','-r','--name-only','-z',tree])
        (copy/'staged-paths').write_bytes(names)
        name = json.loads((copy/'decomp/target.json').read_bytes())['binary']
        source = Path(os.environ.get('IGNITION_ORIGINAL', root/name))
        (copy/name).parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(source,copy/name)
        env = os.environ | {'IGNITION_VC42':str(Path(os.environ.get('IGNITION_VC42',root.parent/'toolchain/msvc420')).resolve())}
        command = [sys.executable,'tools/port_private.py','verify',tree,
                   'import' if parent.returncode else 'preserve',str(root)]
        # Leave room for the longest LINK.EXE input in a native runner.
        layout = proof_layout(root)
        directory = proof_parent(root, tree, layout)
        directory.mkdir(exist_ok=True, parents=True)
        proof = Path(tempfile.mkdtemp(dir=directory, prefix='run-'))
        (proof/'build').mkdir()
        (copy/'build').mkdir(exist_ok=True)
        if sys.platform.startswith('linux') and shutil.which('bwrap'):
            # Overlay command-lifetime source at a stable evidence path. Only build products persist.
            command = ['bwrap','--die-with-parent','--bind','/','/','--dev-bind','/dev','/dev',
                       '--bind',str(copy),str(proof),'--bind',str(proof/'build'),str(proof/'build'),
                       '--chdir',str(proof),'--',*command]
        else:
            env['IGNITION_HANDOFF_REPO'] = str(root)
            # Preserve a path mapping for hosts without mount namespaces.
            (proof/'path-map.json').write_text(json.dumps({str(copy):str(proof)}))
        try:
            subprocess.run(command,cwd=copy,env=env,check=True)
        finally:
            if (copy/'build').is_dir() and any((copy/'build').iterdir()):
                shutil.copytree(copy/'build',proof/'build',dirs_exist_ok=True)
            if (copy/'database/decomp.db').is_file():
                (proof/'database').mkdir(exist_ok=True)
                shutil.copyfile(copy/'database/decomp.db',proof/'database/decomp.db')
        # Only publish after products have reached their durable paths.
        receipt = relocate(json.loads((copy/'qualified.json').read_bytes()), proof)
        receipt['proof_layout'] = layout
        accepted = records(copy)
        verify_behavioral_proofs(receipt, accepted)
        verify_artifacts(receipt)
        receipt['proof_contents'] = seal(receipt)
        print('Verified proof storage:', receipt['proof_contents'], flush=True)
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
                               default_replay_workers, records, replay_contracts, replay_costs,
                               require_promotion, sha)
    from port_batch import changed_records, check_members, review_batch
    from matching_build import build as compile_units, toolchain, write_json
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
    check_members(changes, os.environ.get('RACING_PORT_BATCH'))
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
    batch = review_batch(repo, changes, target['sha256'].lower())
    write_json(ROOT/'build/review-batch.json', batch)
    print(f'Verified {len(batch)} staged reviews for one qualification', flush=True)
    print(f'Replaying {len(accepted)} contracts with up to {workers} workers', flush=True)
    costs = replay_costs(repo) if workers > 1 and mode != 'import' else {}
    print(f'Previous durations for {len(costs)} contracts', flush=True)
    proofs = replay_contracts(ROOT, accepted, manifest, result, workers=workers, costs=costs)
    inherited = inherited_credit(ROOT, rows)
    pending = pending_reviews(baseline, rows, inherited, accepted)
    inventory_file = manifest.with_name('port-inventory.json')
    write_json(inventory_file, rows)
    receipt = dict(port_policy='behavior-v1', tree=tree, proof=str(ROOT), production_link=str(result),
                   linked=linked['image_sha256'], original=target['sha256'].lower(),
                   snapshot=sha(inventory_file), inventory=inventory_file.relative_to(ROOT).as_posix(),
                   inherited_c_rvas=sorted(inherited), behavioral_acceptances=len(proofs),
                   review_batch=[item['rva'] for item in batch],
                   behavioral_proofs=proofs, replay_workers=min(workers, len(accepted)),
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
