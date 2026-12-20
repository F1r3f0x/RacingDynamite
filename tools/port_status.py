"""Report verified porting progress for the current commit or inspect the frozen import."""
import argparse
from collections import Counter
import hashlib
from html import escape
import json
from pathlib import Path
import subprocess

from port_behavior import sha, verify_behavioral_proofs
from port_evidence import BEHAVIOR_POLICIES, find_receipt, locations, read_receipt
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


def port_progress(rows, owners, receipt, accepted):
    inherited = set(receipt['inherited_c_rvas'])
    cpp = set(receipt['cpp_migration_rvas'])
    rvas = {row['rva'] for row in rows}
    if (len(rvas) != len(rows) or rvas != set(owners)
            or not (inherited | set(accepted) | cpp) <= rvas):
        raise ValueError('Source inventory differs from qualified receipt or commit')
    functions = []
    counts = Counter()
    for row in rows:
        rva = row['rva']
        owner = row['owner']
        if owners[rva] != owner or (rva in cpp) != (Path(owner).suffix == '.cpp'):
            raise ValueError('Qualified C compiler ownership differs')
        pure = row['form'] == 'c' and rva not in cpp
        verified = rva in inherited or rva in accepted
        if verified and not pure:
            raise ValueError('Qualified function lacks a pure C implementation')
        category = 'verified_c' if verified else 'cpp' if rva in cpp else 'unreviewed_c' if pure else row['form']
        counts[category] += 1
        functions.append(dict(rva=rva, owner=owner, symbol=row['symbol'], original_bytes=row['original_bytes'],
                              source_form=row['form'], frontend='C++' if rva in cpp else 'C', category=category,
                              inherited_c=rva in inherited, behavioral_verdict='accepted' if rva in accepted else 'unreviewed'))
    summary = dict(total_functions=len(rows), verified_pure_c=counts['verified_c'],
                   inherited_pure_c=len(inherited), behavioral_acceptances=len(accepted),
                   remaining=len(rows)-counts['verified_c'],
                   remaining_by_form={k: counts[k] for k in ('assembly','hybrid','cpp','unreviewed_c','unknown')})
    return summary, sorted(functions, key=lambda r: (r['original_bytes'], r['rva']))


def write_dashboard(path, tree, counts, functions):
    """Publish an offline per-tree view from the same qualified rows as the CLI."""
    rows = ''.join(
        f'<tr><td>0x{r["rva"]:X}</td><td>{escape(r["symbol"])}</td><td>{escape(r["owner"])}</td>'
        f'<td>{escape(r["category"].replace("_", " "))}</td>'
        f'<td>{"Behavior reviewed" if r["behavioral_verdict"] == "accepted" else "Inherited C" if r["inherited_c"] else ""}</td></tr>'
        for r in functions)
    html = f"""<!doctype html><html lang="en"><meta charset="utf-8">
<title>Ignition Windows C port progress</title>
<style>body{{font:16px system-ui;max-width:80em;margin:2em auto;padding:0 1em}}
table{{border-collapse:collapse}}th,td{{padding:.3em .7em;text-align:left;border-bottom:1px solid #999}}</style>
<h1>Ignition Windows C port</h1><p>{counts['verified_pure_c']} of {counts['total_functions']} functions
verified as pure C. {counts['remaining']} remaining.</p><p>{counts['inherited_pure_c']} inherited C definitions,
{counts['behavioral_acceptances']} reviewed behavioral acceptances.</p><p>Qualified tree <code>{escape(tree)}</code></p>
<table><thead><tr><th>RVA</th><th>Function</th><th>Owner</th><th>Status</th><th>Evidence</th></tr></thead>
<tbody>{rows}</tbody></table></html>"""
    path.write_text(html, encoding='utf-8')


def git(root, *args):
    return subprocess.check_output(['git', *args], cwd=root, text=True).strip()


def status(root, number=None, *, baseline=False, remaining=False, fast=False):
    if baseline:
        return historical(root, number)
    commit = git(root, 'rev-parse', 'HEAD')
    tree = git(root, 'rev-parse', commit + '^{tree}')
    basis = 'committed HEAD (fast metadata check)' if fast else 'committed HEAD'
    result = dict(basis=basis, commit=commit, tree=tree)
    receipt_path = find_receipt(root, tree)
    if receipt_path is None:
        return dict(result, qualification='unavailable', reason='No local qualification receipt for this tree',
                    historical_view='--baseline')
    receipt = read_receipt(receipt_path)
    if receipt.get('port_policy') in BEHAVIOR_POLICIES:
        inventory = Path(receipt['proof'])/receipt['inventory']
        if sha(inventory) != receipt['snapshot']:
            raise ValueError('Qualified source inventory changed')
        rows = json.loads(inventory.read_bytes())
    elif 'comparison' in receipt:
        comparison = Path(receipt['proof'])/receipt['comparison']['path']
        if sha(comparison) != receipt['comparison']['sha256']:
            raise ValueError('Qualified production comparison changed')
        rows = json.loads(comparison.read_bytes())['functions']
    else:
        # Earlier gates bound their exported inventory through its canonical snapshot digest.
        rows = None
        for location in locations(root):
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
    verify_behavioral_proofs(receipt, accepted, verify_proof_tree=not fast)
    raw = git(root, 'grep', '-h', '-F', '"analysis_stage":"reconstructed"', commit, '--', 'tracking/records/functions')
    owners = {r['rva']: r['source_path'] for r in map(json.loads, raw.splitlines())}
    summarize = port_progress if receipt.get('port_policy') in BEHAVIOR_POLICIES else progress
    summary, rows = summarize(rows, owners, receipt, accepted)
    result.update(qualification='verified', port_policy=receipt.get('port_policy'),
                  snapshot=receipt['snapshot'],
                  pending_behavioral_rvas=receipt['pending_behavioral_rvas'],
                  proof_contents_checked=not fast)
    if 'replayed_contracts' in receipt:
        result['replayed_contracts'] = receipt['replayed_contracts']
        result['reused_contracts'] = receipt['reused_contracts']
    if number is not None:
        for row in rows:
            if row['rva'] == number:
                return dict(result, function=row, behavioral_record=accepted.get(number))
        raise ValueError(f'RVA outside the qualified comparison: {number:#x}')
    dashboard = receipt_path.with_suffix('.html')
    if receipt.get('port_policy') in BEHAVIOR_POLICIES and dashboard.is_file():
        result['dashboard'] = str(dashboard)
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
    parser.add_argument('--fast', action='store_true',
                        help='Skip full proof directory re-hashing; verify receipt and manifests only')
    args = parser.parse_args()
    if args.remaining and args.rva is not None:
        parser.error('Choose a single RVA or the remaining list')
    print(json.dumps(status(ROOT, args.rva, baseline=args.baseline, remaining=args.remaining, fast=args.fast), indent=2))
