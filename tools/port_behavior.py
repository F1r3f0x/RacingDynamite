"""Validate portable behavioral verdicts and replay their contracts on staged production code."""
import argparse
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys

from port_records import ROOT, encode, read_rows

@dataclass(frozen=True)
class Contract:
    rva: int
    coff_symbol: str
    runner: str
    fixtures: tuple[str, ...]
    evidence_dir: Path
    negative_exit: int


# A review selects a known contract. Only the registry supplies executable paths.
CONTRACTS = {
    'lisa-textured-batch-v1': Contract(
        0x4BB90, '_Lisa_EmitTexturedPolygonBatch', 'tests/lisa_batch/run.py',
        ('tests/lisa_batch/contract.py', 'tests/lisa_batch/caller.c'),
        Path('build/lisa-batch-contract'), 42),
}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def records(root):
    baseline = {r['rva']: r for r in read_rows(root/'tracking/baseline.jsonl')}
    result = {}
    for path in sorted((root/'tracking/behavior').glob('*.json')):
        record = json.loads(path.read_bytes())
        rva = record['rva']
        spec = CONTRACTS.get(record['contract'])
        if (not spec or spec.rva != rva or path.stem != hex(rva) or rva in result
                or record['verdict'] != 'accepted' or record['form'] != 'c'
                or (record['owner'], record['symbol']) !=
                (baseline[rva]['owner'], baseline[rva]['symbol'])
                or not record['scope'] or not record['exclusions']):
            raise ValueError(f'Invalid behavioral verdict in {path.name}')
        if record['fixtures'] != {name: sha(root/name) for name in (spec.runner, *spec.fixtures)}:
            raise ValueError(f'Contract changed since review for {rva:#x}')
        review = record['review']
        for field in ('result_sha256', 'owner_sha256', 'cases_sha256', 'link_report_sha256'):
            if not re.fullmatch('[0-9a-f]{64}', review[field]):
                raise ValueError('Invalid reviewed digest: ' + field)
        if not re.fullmatch('[0-9a-f]{40}', review['commit']):
            raise ValueError('Invalid reviewed source commit')
        result[rva] = record
    return result


def check_result(record, evidence, target, owner_hash, link_hash):
    review = record['review']
    comparison = evidence['candidate_comparison']
    row = comparison['root']
    if (evidence['target'] != target or evidence['sources']['candidate'] != owner_hash
            or evidence['sources']['negative'] == owner_hash
            or evidence['production_link_sha256'] != link_hash
            or (row['rva'], row['symbol'], row['implementation']['form']) !=
            (record['rva'], record['symbol'], record['form'])):
        raise ValueError('Contract inputs or compiled target differ')
    cases = evidence['cases']
    failures = [c['case'] for c in cases if not all(
        c['comparisons']['candidate'][key] is True for key in ('final_equal', 'ordered_writes_equal'))]
    detected = sum(c['comparisons']['negative']['final_equal'] is False for c in cases)
    if (failures or len({c['case'] for c in cases}) != len(cases)
            or len(cases) != review['cases'] or not 0 < detected == review['mutation_detections']
            or hashlib.sha256(encode(cases).encode()).hexdigest() != review['cases_sha256']):
        raise ValueError(f'Differential cases, oracle, or mutation control differ: {failures}')
    codes = {name: outcome['exit_code'] for name, outcome in evidence['native'].items()}
    expected = {'candidate': 0, 'negative': CONTRACTS[record['contract']].negative_exit}
    if codes != expected or codes != review['native_exit_codes']:
        raise ValueError('Native caller or mutation control failed')


def verify_review(repo, record, target):
    review = record['review']
    relative = Path(review['result'])
    if (relative.is_absolute() or '..' in relative.parts or relative.name != 'result.json'
            or relative.parent.parent != CONTRACTS[record['contract']].evidence_dir):
        raise ValueError('Invalid private review path')
    path = repo/relative
    if sha(path) != review['result_sha256']:
        raise ValueError('Reviewed evidence changed')
    candidate = subprocess.check_output(['git', 'show', review['commit'] + ':' + record['owner']], cwd=repo)
    if hashlib.sha256(candidate).hexdigest() != review['owner_sha256']:
        raise ValueError('Reviewed source differs from candidate commit')
    data = json.loads(path.read_bytes())
    check_result(record, data, target.lower(), review['owner_sha256'], review['link_report_sha256'])
    row = data['candidate_comparison']['root']
    if review['comparison'] != dict(state=row['state'], original_bytes=row['original_size'],
                                    rebuilt_bytes=row['rebuilt_size']):
        raise ValueError('Reviewed byte comparison differs')


def replay(root, record, manifest, link_report):
    from matching_core import Coff

    contract = CONTRACTS[record['contract']]
    directory = root/contract.evidence_dir
    previous = set(directory.glob('*/result.json'))
    subprocess.run([sys.executable, contract.runner, '--production-link', str(link_report)], cwd=root, check=True)
    evidence_path, = set(directory.glob('*/result.json')) - previous
    evidence = json.loads(evidence_path.read_bytes())
    target = json.loads((root/'decomp/target.json').read_bytes())['sha256'].lower()
    owner = record['owner']
    check_result(record, evidence, target, sha(root/owner), sha(link_report))
    def body(build_manifest):
        item = json.loads(build_manifest.read_bytes())['objects'][owner]
        obj = root/item['object']
        if sha(obj) != item['sha256']:
            raise ValueError('Owner object differs from build manifest')
        return Coff(obj.read_bytes()).function(contract.coff_symbol)
    if body(manifest) != body(root/evidence['candidate_comparison']['manifest']):
        raise ValueError('Production instructions or relocations differ from the tested callback')
    return dict(rva=record['rva'], result=evidence_path.relative_to(root).as_posix(),
                sha256=sha(evidence_path))


def pending_ports(baseline, functions, accepted):
    imported = {r['rva']: r['form'] for r in baseline}
    return sorted(row['rva'] for row in functions if row['rva'] not in accepted
                  and imported[row['rva']] in ('assembly', 'hybrid')
                  and row['implementation']['form'] == 'c' and row['state'] == 'different')


def require_promotion(receipt, tree, accepted):
    if receipt['tree'] != tree or receipt['pending_behavioral_rvas']:
        raise ValueError('Tree lacks complete behavioral qualification')
    proofs = receipt['behavioral_proofs']
    if (sorted(p['rva'] for p in proofs) != sorted(accepted)
            or receipt['behavioral_acceptances'] != len(accepted)):
        raise ValueError('Receipt does not cover the behavioral ledger')
    for p in proofs:
        result = Path(receipt['proof'])/p['result']
        if sha(result) != p['sha256']:
            raise ValueError('Qualified replay evidence changed')
        if json.loads(result.read_bytes())['production_link_sha256'] != sha(Path(receipt['production_link'])):
            raise ValueError('Qualified production link evidence changed')


def promotion(topic, master=None):
    def git(root, *args):
        return subprocess.check_output(['git', *args], cwd=root, text=True).strip()

    commit = git(topic, 'rev-parse', 'HEAD')
    tree = git(topic, 'rev-parse', commit + '^{tree}')
    if git(topic, 'status', '--porcelain'):
        raise ValueError('Qualification requires a clean topic checkout')
    receipt = json.loads((topic/'build/port-receipts'/f'{tree}.json').read_bytes())
    require_promotion(receipt, tree, records(topic))
    if master is not None:
        if git(master, 'symbolic-ref', '--short', 'HEAD') != 'master' or git(master, 'status', '--porcelain'):
            raise ValueError('Promotion requires a clean master checkout')
        if git(topic, 'rev-parse', '--path-format=absolute', '--git-common-dir') != git(
                master, 'rev-parse', '--path-format=absolute', '--git-common-dir'):
            raise ValueError('Topic and master must share a repository')
        git(master, 'merge', '--ff-only', commit)
        if git(master, 'rev-parse', 'HEAD') != commit:
            raise ValueError('Master did not advance to the qualified commit')
    return commit


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--merge-master', type=Path, metavar='WORKTREE')
    print('Qualified commit:', promotion(ROOT, parser.parse_args().merge_master))
