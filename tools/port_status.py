"""Report verified porting progress for the current commit or inspect the frozen import."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import subprocess

from port_behavior import sha, verify_behavioral_proofs
from port_records import ROOT, encode, read_rows

MATCHED = {'relocation_match', 'exact_function'}


def historical(root, rva):
    meta = json.loads((root/'tracking/import.json').read_bytes())
    notes = json.loads((root/'tracking/handoffs/import-notes.json').read_bytes())
    if meta['snapshot'] != notes['snapshot']:
        raise ValueError('Resume records belong to a different import')
    if rva is None:
        return dict(basis='historical import', legacy_commit=meta['commit'], snapshot=meta['snapshot'],
                    states=meta['states'], accepted_byte_union=meta['accepted_byte_union'],
                    forms=meta['source_forms'], historical_blocker_warnings=notes['warnings'])
    rows = read_rows(root/'tracking/baseline.jsonl')
    handoffs = read_rows(root/'tracking/handoffs/blockers.jsonl')
    row = next((r for r in rows if r['rva'] == rva), None)
    if row is None:
        raise ValueError(f'RVA outside the imported inventory: {rva:#x}')
    return dict(basis='historical import', baseline=row,
                handoff=next((r for r in handoffs if r['rva'] == rva), None))


def progress(rows, owners, receipt, accepted):
    cpp = set(receipt['cpp_migration_rvas'])
    states = Counter(r['state'] for r in rows)
    rvas = {r['rva'] for r in rows}
    if (len(rvas) != len(rows) or states != receipt['states'] or not cpp <= rvas
            or not set(accepted) <= rvas or not rvas <= owners.keys()):
        raise ValueError('Comparison inventory differs from the qualification receipt or commit')
    result = []
    for row in rows:
        rva = row['rva']
        form = row['implementation']['form']
        frontend = 'C++' if rva in cpp else 'C'
        pure = frontend == 'C' and form == 'c'
        matched = row['state'] in MATCHED
        if rva in accepted and not pure:
            raise ValueError(f'Accepted function lacks a pure C implementation: {rva:#x}')
        verified = pure and (matched or rva in accepted)
        category = 'verified_c' if verified else ('cpp' if rva in cpp else 'unreviewed_c' if pure else form)
        result.append(dict(rva=rva, symbol=row['symbol'], owner=owners[rva], frontend=frontend,
                           source_form=form, byte_state=row['state'], original_bytes=row['original_size'],
                           behavioral_verdict='accepted' if rva in accepted else 'unreviewed',
                           category=category))
    counts = Counter(row['category'] for row in result)
    summary = dict(total_functions=len(rows), verified_pure_c=counts['verified_c'],
                   pure_c_byte_matches=sum(r['category'] == 'verified_c' and r['byte_state'] in MATCHED for r in result),
                   behavioral_acceptances=len(accepted), remaining=len(rows)-counts['verified_c'],
                   remaining_by_form={key: counts[key] for key in ('assembly','hybrid','cpp','unreviewed_c','unknown')},
                   byte_states=dict(states), matched_byte_union=receipt['byte_union'])
    return summary, sorted(result, key=lambda r: (r['original_bytes'], r['rva']))


def git(root, *args):
    return subprocess.check_output(['git', *args], cwd=root, text=True).strip()


def status(root, number=None, *, baseline=False, remaining=False):
    if baseline:
        return historical(root, number)
    commit = git(root, 'rev-parse', 'HEAD')
    tree = git(root, 'rev-parse', commit + '^{tree}')
    result = dict(basis='committed HEAD', commit=commit, tree=tree)
    name = Path('build/port-receipts')/f'{tree}.json'
    worktrees = git(root, 'worktree', 'list', '--porcelain', '-z').split('\0')
    locations = [root] + [Path(entry.removeprefix('worktree ')) for entry in worktrees if entry.startswith('worktree ')]
    receipt_path = next((p/name for p in locations if (p/name).is_file()), None)
    if receipt_path is None:
        return dict(result, qualification='unavailable', reason='No local qualification receipt for this tree',
                    historical_view='--baseline')
    receipt = json.loads(receipt_path.read_bytes())
    if receipt['tree'] != tree:
        raise ValueError('Qualification receipt belongs to another tree')
    if 'comparison' in receipt:
        comparison = Path(receipt['proof'])/receipt['comparison']['path']
        if sha(comparison) != receipt['comparison']['sha256']:
            raise ValueError('Qualified production comparison changed')
        rows = json.loads(comparison.read_bytes())['functions']
    else:
        # Earlier gates bound their exported inventory through its canonical snapshot digest.
        rows = None
        for location in locations:
            export = location/'docs/tracking/windows_inventory.json'
            if not export.is_file():
                continue
            inventory = json.loads(export.read_bytes())
            if inventory.pop('snapshot_id') != receipt['snapshot']:
                continue
            if hashlib.sha256(encode(inventory).encode()).hexdigest() != receipt['snapshot']:
                raise ValueError('Qualified inventory export changed')
            rows = [f['matching'] for f in inventory['functions'] if f['matching'].get('fresh')]
            break
        if rows is None or 'cpp_migration_rvas' not in receipt:
            return dict(result, qualification='unavailable', reason='No verified frontend inventory for this receipt',
                        historical_view='--baseline')
    # Read ownership and verdicts at the qualified commit even during an unrelated working-tree trial.
    paths = git(root, 'ls-tree', '-r', '--name-only', commit, '--', 'tracking/behavior').splitlines()
    accepted = {}
    for path in paths:
        record = json.loads(git(root, 'show', f'{commit}:{path}'))
        accepted[record['rva']] = record
    verify_behavioral_proofs(receipt, accepted)
    raw = git(root, 'grep', '-h', '-F', '"analysis_stage":"reconstructed"', commit, '--', 'tracking/records/functions')
    owners = {r['rva']: r['source_path'] for r in map(json.loads, raw.splitlines())}
    summary, rows = progress(rows, owners, receipt, accepted)
    result.update(qualification='verified', snapshot=receipt['snapshot'],
                  pending_behavioral_rvas=receipt['pending_behavioral_rvas'])
    if number is not None:
        for row in rows:
            if row['rva'] == number:
                return dict(result, function=row, behavioral_record=accepted.get(number))
        raise ValueError(f'RVA outside the qualified comparison: {number:#x}')
    result.update(summary, cpp_migration_targets=[r for r in rows if r['category'] == 'cpp'])
    if remaining:
        result['remaining_functions'] = [r for r in rows if r['category'] != 'verified_c']
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--baseline', action='store_true', help='Show the historical import')
    mode.add_argument('--remaining', action='store_true', help='List all unfinished functions by size and RVA')
    parser.add_argument('--rva', type=lambda value: int(value, 0))
    args = parser.parse_args()
    if args.remaining and args.rva is not None:
        parser.error('Choose a single RVA or the remaining list')
    print(json.dumps(status(ROOT, args.rva, baseline=args.baseline, remaining=args.remaining), indent=2))
