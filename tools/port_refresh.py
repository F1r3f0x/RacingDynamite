"""Dry-run-by-default tool to refresh behavioral reviews whose shared fixture hashes changed."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

from port_records import ROOT, encode


def find_stale_reviews(root=ROOT, *, rvas=None):
    """Return reviews in tracking/behavior/ whose pinned fixture hashes differ from disk."""
    from port_behavior import load_modular_contracts, sha
    contracts = load_modular_contracts(root)
    stale = []
    for path in sorted((root/'tracking/behavior').glob('*.json')):
        record = json.loads(path.read_bytes())
        rva = record['rva']
        if rvas and rva not in rvas:
            continue
        spec = contracts.get(record['contract'])
        if spec is None:
            continue
        expected = {name: sha(root/name) for name in (spec.runner, *spec.fixtures)}
        if record.get('fixtures') != expected:
            changed = sorted(k for k in expected.keys() | record.get('fixtures', {}).keys()
                             if expected.get(k) != record.get('fixtures', {}).get(k))
            stale.append(dict(path=path, record=record, spec=spec, expected_fixtures=expected, changed=changed))
    return stale


def refresh_reviews(root=ROOT, *, rvas=None, apply=False, workers=None):
    from port_behavior import default_replay_workers
    stale = find_stale_reviews(root, rvas=rvas)
    if not stale:
        print('All behavioral review fixture hashes are current.')
        return []
    print(f'Found {len(stale)} stale review(s): ' + ', '.join(f"{s['record']['rva']:#x}" for s in stale))
    if not apply:
        for item in stale:
            print(f"  {item['record']['rva']:#x} ({item['record']['contract']}): changed {', '.join(item['changed'])}")
        print('Dry run only. Re-run under ../run-build-scratch.py --private-wine with --apply to replay and update.')
        return stale

    scratch = os.environ.get('RACING_BUILD_SCRATCH')
    if not scratch or not Path(scratch).is_dir():
        raise ValueError('Refreshing with --apply requires ../run-build-scratch.py --private-wine')
    workers = workers or default_replay_workers()

    from port_behavior import check_result, replay_environment, sha
    from port_compile import compile_units_parallel
    from port_link import link_port
    from port_records import bootstrap
    from windows_tracking import inventory

    head_commit = subprocess.check_output(['git', 'rev-parse', '--verify', 'HEAD'], cwd=root, text=True).strip()
    unique_owners = sorted({item['record']['owner'] for item in stale})
    for owner in unique_owners:
        committed = subprocess.check_output(['git', 'show', f'{head_commit}:{owner}'], cwd=root)
        if committed != (root / owner).read_bytes():
            raise ValueError(f'Commit or revert working-tree edits to {owner} before refreshing fixture hashes')

    bootstrap(root)
    sources = sorted({f['source_path'] for f in inventory(root) if f['analysis_stage'] == 'reconstructed'})
    manifest = compile_units_parallel(root, sources, workers=workers)
    link_report = link_port(root, manifest)
    link_sha = sha(link_report)
    target = json.loads((root/'decomp/target.json').read_bytes())['sha256'].lower()

    def build_owner(owner):
        with replay_environment() as env:
            return owner, compile_units_parallel(root, [owner], workers=1, env_override=env)

    owner_manifests = {}
    with ThreadPoolExecutor(max_workers=min(workers, len(unique_owners))) as pool:
        for owner, owner_manifest in pool.map(build_owner, unique_owners):
            owner_manifests[owner] = owner_manifest

    def run_contract(item):
        rec = item['record']
        spec = item['spec']
        owner = rec['owner']
        directory = root/spec.evidence_dir
        directory.mkdir(parents=True, exist_ok=True)
        before = set(directory.glob('*/result.json'))
        with replay_environment() as env:
            subprocess.run([sys.executable, spec.runner, '--production-link', str(link_report),
                            '--owner-manifest', str(owner_manifests[owner])],
                           cwd=root, env=env, check=True)
        evidence_path, = set(directory.glob('*/result.json')) - before
        return evidence_path

    with ThreadPoolExecutor(max_workers=min(workers, len(stale))) as pool:
        evidence_paths = list(pool.map(run_contract, stale))

    updated = []
    for item, evidence_path in zip(stale, evidence_paths, strict=True):
        rec = item['record']
        owner = rec['owner']
        evidence = json.loads(evidence_path.read_bytes())
        new_cases_sha = hashlib.sha256(encode(evidence['cases']).encode()).hexdigest()
        new_codes = {name: outcome['exit_code'] for name, outcome in evidence['native'].items()}
        new_detections = sum(c['comparisons']['negative']['final_equal'] is False for c in evidence['cases'])
        review = rec['review']
        if (new_cases_sha != review['cases_sha256'] or len(evidence['cases']) != review['cases']
                or new_detections != review['mutation_detections'] or new_codes != review['native_exit_codes']):
            raise ValueError(f"Refreshed replay changed observable outcome for {rec['rva']:#x}; review manually")
        owner_sha = sha(root/owner)
        check_result(rec, evidence, target, owner_sha, link_sha)
        del evidence
        rec['fixtures'] = item['expected_fixtures']
        review['commit'] = head_commit
        review['owner_sha256'] = owner_sha
        review['result'] = evidence_path.relative_to(root).as_posix()
        review['result_sha256'] = sha(evidence_path)
        review['link_report_sha256'] = link_sha
        if 'source_ref' in review:
            new_ref = f"refs/candidates/refresh-{rec['contract']}/{head_commit}"
            subprocess.run(['git', 'update-ref', new_ref, head_commit], cwd=root, check=True)
            review['source_ref'] = new_ref
        item['path'].write_text(json.dumps(rec, indent=2) + '\n', encoding='utf-8')
        updated.append(rec['rva'])
        print(f"Refreshed {rec['rva']:#x} -> {review['result']}")
    return updated


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--apply', action='store_true', help='Replay and update stale tracking/behavior/*.json files')
    parser.add_argument('--rva', action='append', default=[], help='Restrict to specific RVA(s)')
    parser.add_argument('--workers', type=int)
    args = parser.parse_args()
    rvas = {int(v, 0) for item in args.rva for v in item.split(',') if v.strip()}
    refresh_reviews(ROOT, rvas=rvas or None, apply=args.apply, workers=args.workers)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
