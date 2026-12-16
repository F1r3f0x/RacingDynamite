"""Plan related ports and validate exactly the reviews in a staged change."""
from collections import defaultdict
from pathlib import Path
import subprocess

from port_behavior import CONTRACTS, batch_entry, verify_review


def groups(remaining, size):
    """Suggest work sharing a production owner. Never drop a singleton."""
    if size < 2:
        raise ValueError('Batch size must be at least two')
    by_owner = defaultdict(list)
    for row in remaining:
        by_owner[row['owner']].append(row)
    return [rows[i:i+size] for rows in by_owner.values() for i in range(0, len(rows), size)]


def changed_records(repo, tree, accepted, *, initial=False):
    if initial:
        return list(accepted.values())
    # One checked diff across the entire ledger. No rename detection or
    # external diff drivers, and no treating a Git error as an empty batch.
    raw = subprocess.check_output(
        ['git', 'diff', '--no-ext-diff', '--no-renames', '--name-only', '-z',
         'HEAD', tree, '--', 'tracking/behavior/'], cwd=repo)
    changed = {p.decode() for p in raw.split(b'\0') if p and p.endswith(b'.json')}
    records = []
    for rva, row in accepted.items():
        name = f'tracking/behavior/{rva:#x}.json'
        if name in changed:
            records.append(row)
            changed.remove(name)
    if changed:
        raise ValueError(f'Changed verdicts missing from ledger: {sorted(changed)}')
    return records


def check_members(rows, expected):
    if expected is not None:
        want = [int(value, 0) for value in expected.split(',')]
        if len(want) < 2 or len(set(want)) != len(want):
            raise ValueError('RACING_PORT_BATCH requires distinct RVAs for at least two reviews')
        if sorted(want) != sorted(row['rva'] for row in rows):
            raise ValueError('RACING_PORT_BATCH must match all staged behavioral reviews')


def review_batch(repo, rows, target):
    """Verify each changed record independently against its source and evidence."""
    results, outputs = set(), set()
    batch = []
    for record in rows:
        review = record['review']
        result = (Path(repo)/review['result']).resolve()
        output = CONTRACTS[record['contract']].evidence_dir
        if result in results or output in outputs:
            raise ValueError('Each review needs a distinct report and replay directory')
        results.add(result)
        outputs.add(output)
        verify_review(repo, record, target)
        batch.append(batch_entry(record))
    return batch
