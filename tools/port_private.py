"""Verify the actual staged tree with authenticated inputs and rebuild the production image."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from port_records import ROOT, bootstrap, read_rows


def staged(root):
    git = ['git','-C',str(root)]
    tree = subprocess.check_output([*git,'write-tree']).decode().strip()
    parent = subprocess.run([*git,'rev-parse','--verify','-q','HEAD'],capture_output=True)
    if parent.returncode == 0:
        removed = subprocess.check_output([*git,'diff','--no-renames','--name-only','--diff-filter=D',
                                           'HEAD',tree,'--','tracking/behavior/'])
        if removed:
            raise ValueError('Previously accepted behavioral verdict removed')
        for name in ('tracking/import.json','tracking/baseline.jsonl','decomp/target.json'):
            if subprocess.run([*git,'diff','--quiet','HEAD',tree,'--',name]).returncode:
                raise ValueError('Immutable import record changed: ' + name)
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
        proof_parent = root/'build/port-proofs'/tree
        proof_parent.mkdir(exist_ok=True, parents=True)
        proof = Path(tempfile.mkdtemp(dir=proof_parent,prefix='run-'))
        (proof/'build').mkdir()
        (copy/'build').mkdir(exist_ok=True)
        if sys.platform.startswith('linux') and shutil.which('bwrap'):
            # Overlay command-lifetime source at a stable evidence path. Only build products persist.
            command = ['bwrap','--die-with-parent','--bind','/','/','--dev-bind','/dev','/dev',
                       '--bind',str(copy),str(proof),'--bind',str(proof/'build'),str(proof/'build'),
                       '--chdir',str(proof),'--',*command]
        else:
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
    if subprocess.check_output([*git,'write-tree']).decode().strip() != tree:
        raise ValueError('Index changed during qualification')


def verify(tree, mode, repo):
    from port_behavior import (compiled_language, cpp_owners, pending_ports, records, replay_contracts,
                               require_promotion, sha, verify_review)
    from matching_build import toolchain
    from port_check import check
    from workflow import (check_imports, check_production_report, enforce, protected)
    from windows_tracking import inventory, record_matching, export, audit
    from source_forms import implementation_forms, enforce_c_first
    from verify_matching import run
    from module_ownership import validate
    from source_audit import definitions
    from build_directplay_imports import build as directplay
    from build_directinput_imports import build as directinput
    from link_production import link
    check(ROOT,(ROOT/'staged-paths').read_bytes().decode().split('\0')[:-1])
    subprocess.run([sys.executable,'-m','unittest','discover','-s','tests','-p','test_port_*.py'],
                   cwd=ROOT,check=True)
    bootstrap(ROOT)
    funcs = inventory(ROOT)
    validate(ROOT,funcs,lambda text:{d['symbol']:d for d in definitions(text)})
    check_imports(ROOT)
    meta = json.loads((ROOT/'tracking/import.json').read_bytes())
    report = run(ROOT,record=False)
    required, forms = protected(ROOT,None,source_forms=True)
    current_forms = implementation_forms(ROOT,funcs)
    if mode != 'import':
        old, old_forms = protected(repo,source_forms=True)
        if old - required:
            raise ValueError('Previously qualified RVAs disappeared from tracking')
        required |= old
        enforce_c_first(old_forms,current_forms)
    enforce(report,required)
    observed = {r['rva'] for r in report['functions'] if r['state'] in ('relocation_match','exact_function')}
    if observed - required:
        raise ValueError('Add newly verified RVAs and forms to tracking/qualified.jsonl: ' +
                         ', '.join(hex(r) for r in sorted(observed-required)))
    enforce_c_first(forms,current_forms)
    check_production_report(ROOT,report)
    record_matching(report,ROOT)
    data = audit(ROOT)
    export(ROOT,data=data)
    export(ROOT,check=True,data=data)
    by_rva = {r['rva']:r for r in report['functions']}
    if mode == 'import':
        for old in read_rows(ROOT/'tracking/baseline.jsonl'):
            new = by_rva[old['rva']]
            for key in ('state','original_sha256','object_code_sha256'):
                if new.get(key) != old[key]:
                    raise ValueError(f'Imported {old["symbol"]} differs in {key}')
            if new['implementation']['form'] != old['form']:
                raise ValueError('Imported source form differs: ' + old['symbol'])
        if data['summary']['matched_code_bytes'] != meta['accepted_byte_union']:
            raise ValueError('Imported byte coverage differs')
    def artifact(suffix):
        name, = [p for p in report['artifacts'] if p.endswith('/'+suffix)]
        return ROOT/name
    builds = [name for name in report['artifacts'] if name.endswith('/build.json')]
    manifest, = [ROOT/p for p in builds if len(json.loads((ROOT/p).read_bytes()).get('objects',{})) >= 60]
    baseline = read_rows(ROOT/'tracking/baseline.jsonl')
    build = json.loads(manifest.read_bytes())
    compiler = toolchain(ROOT)
    config = json.loads((ROOT/'decomp/matching.json').read_bytes())
    languages = {source: compiled_language(ROOT, source, manifest, build, compiler, config)
                 for source in build['objects']}
    current_cpp = {f['rva']: f['source_path'] for f in funcs if f['rva'] in by_rva
                   and languages[f['source_path']] == 'C++'}
    allowed_cpp = {r['rva'] for r in baseline if Path(r['owner']).suffix == '.cpp'}
    if mode != 'import' and current_cpp:
        parent = subprocess.run(['git','grep','-h','-F','.cpp"', 'HEAD','--','tracking/records/functions'],
                                cwd=repo,capture_output=True,check=False)
        if parent.returncode not in (0, 1):
            parent.check_returncode()
        rows = [json.loads(line) for line in parent.stdout.splitlines()]
        allowed_cpp &= cpp_owners({r['rva']: r for r in rows}).keys()
    if set(current_cpp) - allowed_cpp:
        raise ValueError('New or previously migrated functions compiled as C++')
    result = link(manifest,directplay(),directinput(),ROOT,artifact('zero-fill.json'),
                  artifact('renderer-state.json'),artifact('cdp-dispatch.json'))
    linked = json.loads(result.read_bytes())
    if linked['state'] != 'linked_vendor_unverified':
        raise ValueError('Production link failed: ' + linked['state'])
    if mode == 'import' and linked['image_sha256'] != meta['linked_image_sha256']:
        raise ValueError('Imported production image differs: ' + linked['image_sha256'])
    accepted = records(ROOT)
    for rva, record in accepted.items():
        path = f'tracking/behavior/{rva:#x}.json'
        if mode == 'import' or subprocess.run(
                ['git','diff','--quiet','HEAD',tree,'--',path], cwd=repo).returncode:
            verify_review(repo, record, meta['original_sha256'])
    proofs = replay_contracts(ROOT, accepted, manifest, result)
    pending = pending_ports(baseline, report['functions'], accepted, current_cpp)
    comparison = manifest.with_name('comparison.json')
    receipt = dict(comparison=dict(path=comparison.relative_to(ROOT).as_posix(), sha256=sha(comparison)),
                   tree=tree,proof=str(ROOT),production_link=str(result),states=data['summary']['matching_states'],snapshot=data['snapshot_id'],
                   byte_union=data['summary']['matched_code_bytes'],linked=linked['image_sha256'],
                   original=meta['original_sha256'],behavioral_acceptances=len(proofs),
                   behavioral_proofs=proofs,pending_behavioral_rvas=pending,cpp_migration_rvas=sorted(current_cpp))
    branch = subprocess.run(['git','symbolic-ref','-q','--short','HEAD'],cwd=repo,
                            capture_output=True,text=True)
    if branch.stdout.strip() == 'master':
        require_promotion(receipt, tree, accepted)
    if mode == 'import':
        from port_control import replay
        receipt['lisa_control'] = replay()
    (repo/'build/port-receipts').mkdir(exist_ok=True,parents=True)
    (repo/'build/port-receipts'/f'{tree}.json').write_text(json.dumps(receipt,indent=2)+'\n')
    print(json.dumps(receipt))


if __name__ == '__main__':
    if sys.argv[1:] == ['staged']:
        staged(ROOT)
    else:
        _, _, tree, mode, repo = sys.argv
        verify(tree,mode,Path(repo))
