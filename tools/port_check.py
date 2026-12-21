"""Check distributable files and portable metadata using only Python and Git."""
import argparse
from collections import Counter
import json
import re
from pathlib import Path
import sqlite3
from contextlib import closing
import subprocess
import sys
from port_records import ROOT, populate, read_rows, validate
from port_handoff import recover
from port_behavior import load_modular_contracts, records

MAX_FILE = 2_000_000
MAX_TOTAL = 25_000_000
MAX_FIXTURES = 20_000_000
MAX_PORT = 15_000_000
BASELINE = {'relocation_match': 733, 'different': 70}
ROOT_FILES = {'.gitattributes','.gitignore','.python-version','AGENTS.md','AUTHORS','README.md',
              'CHANGELOG.md','LICENSE','pyproject.toml','uv.lock'}
SUFFIXES = {'.py','.md','.c','.cpp','.h','.hpp','.inl','.cmake','.asm','.json','.jsonl','.sql','.html','.patch',
            '.wibo','.txt','.sh','.fish','.yml'}
ROOT_DIRS = {'tools','tests','docs','tracking','decomp','database','port','.githooks','.github'}
GENERATED = {'docs/dashboard.html','docs/ghidra/functions.md','docs/tracking/windows_inventory.json'}


def preserve(root, base, tree=None):
    """Protect the base revision using the same rules in CI and the index hook."""
    def git(*args):
        return subprocess.check_output(['git', *args], cwd=root)

    old = git('rev-parse', '--verify', '--end-of-options', base + '^{tree}').decode().strip()
    revisions = [old, tree] if tree else [old]
    removed = git('diff', '--no-renames', '--name-only', '--diff-filter=DT',
                  *revisions, '--', 'tracking/behavior/')
    if removed:
        raise ValueError('Previously accepted behavioral verdict removed: ' + removed.decode().strip())
    frozen = ['tracking/import.json', 'tracking/baseline.jsonl', 'decomp/target.json']
    if git('ls-tree', old, '--', 'tracking/inherited_c.jsonl'):
        frozen.append('tracking/inherited_c.jsonl')
    changed = git('diff', '--no-renames', '--name-only', *revisions, '--', *frozen)
    if changed:
        raise ValueError('Immutable import record changed: ' + changed.decode().strip())


def ci_base(before, root=ROOT):
    # A first push has no previous tip. Compare the new tip with its parent
    # when present. A root import has no predecessor.
    if before == '0' * 40:
        parents = subprocess.check_output(['git', 'rev-list', '--parents', '-1', 'HEAD'],
                                          cwd=root, text=True).split()
        return parents[1] if len(parents) > 1 else None
    if not before:
        raise ValueError('Missing base revision')
    return before


def _fixture_paths(root):
    contracts = load_modular_contracts(root)
    paths = set()
    for record in records(root).values():
        paths.update(record.get('fixtures', ()))
        cid = record.get('contract')
        spec = contracts.get(cid) if cid else None
        if spec is not None:
            paths.add(spec.runner)
            paths.update(spec.fixtures)
    return paths


def check_files(root, names, *, fixtures=None):
    total = 0
    port_bytes = 0
    tests = {}
    for name in names:
        path = Path(name)
        if (path.is_absolute() or '..' in path.parts or name in GENERATED or
            name not in ROOT_FILES and not (path.parts[0] in ROOT_DIRS and
                (path.suffix in SUFFIXES or name == '.githooks/pre-commit')) or
            path.parts[0] == 'database' and name != 'database/schema.sql'):
            raise ValueError('Unexpected tracked file: ' + name)
        source = root / path
        if source.is_symlink() or source.stat().st_size > MAX_FILE:
            raise ValueError('Symlink or oversized file: ' + name)
        raw = source.read_bytes()
        if b'\0' in raw or raw.startswith((b'MZ',b'\x7fELF',b'PK\x03\x04',b'SQLite format')):
            raise ValueError('Binary payload: ' + name)
        total += len(raw)
        if name.startswith('tests/'):
            tests[name] = len(raw)
        elif name.startswith('port/'):
            port_bytes += len(raw)
    # Validate tracked paths and payloads before parsing contracts. Only
    # reviewed contract test fixtures get a separate budget in the real gate.
    if fixtures is None:
        fixtures = _fixture_paths(root)
    fixture_bytes = sum(size for name, size in tests.items() if name in fixtures)
    project_bytes = total - fixture_bytes - port_bytes
    for label, size, limit in [('project', project_bytes, MAX_TOTAL),
                               ('reviewed tests', fixture_bytes, MAX_FIXTURES),
                               ('port', port_bytes, MAX_PORT)]:
        if size > limit:
            raise ValueError(f'Review {label} size budget: {size} bytes exceeds {limit}')
        if size * 100 >= limit * 85:
            print(f'::warning::{label} uses {size:,} of {limit:,} bytes', file=sys.stderr)
    if (project_bytes + fixture_bytes) * 100 >= MAX_TOTAL * 85:
        extra = f', {port_bytes:,} port' if port_bytes else ''
        print(f'Tracked bytes: {project_bytes:,} project, {fixture_bytes:,} reviewed tests{extra}.')
    return total


def check(root, names):
    total = check_files(root, names)
    with closing(sqlite3.connect(':memory:')) as conn, conn:
        populate(root, conn)
        validate(root, conn)
    data = read_rows(root/'tracking/baseline.jsonl')
    meta = json.loads((root/'tracking/import.json').read_bytes())
    if Counter(r['state'] for r in data) != BASELINE or meta['states'] != BASELINE:
        raise ValueError('Imported results differ')
    inherited = read_rows(root/'tracking/inherited_c.jsonl')
    previous_c = {r['rva'] for r in data if r['state'] in ('relocation_match','exact_function')
                  and r['form'] == 'c' and Path(r['owner']).suffix == '.c'}
    if ([r['rva'] for r in inherited] != sorted(previous_c)
            or any(not re.fullmatch('[0-9a-f]{64}', r['definition_sha256']) for r in inherited)):
        raise ValueError('Invalid inherited C cutover inventory')
    for row in read_rows(root/'tracking/handoffs/lisa.jsonl'):
        recover(root,row['name'])
    print(f'Checked {len(names)} files, {total:,} bytes, {len(data)} dispositions and three LISA source blobs.')


def budget_report(root, names):
    from collections import defaultdict
    fixtures = _fixture_paths(root)
    by_bucket = defaultdict(lambda: [0, 0])
    unreferenced_tests = []
    total = fixture_bytes = port_bytes = 0
    for name in names:
        size = (root / name).stat().st_size
        total += size
        if name.startswith('tests/') and name in fixtures:
            fixture_bytes += size
            bucket = 'tests/ (fixture budget)'
        else:
            if name.startswith('tests/'):
                unreferenced_tests.append((size, name))
            elif name.startswith('port/'):
                port_bytes += size
            parts = Path(name).parts
            bucket = '/'.join(parts[:2]) if parts[0] in ('docs', 'decomp', 'tracking', 'port') and len(parts) > 1 else parts[0]
        by_bucket[bucket][0] += 1
        by_bucket[bucket][1] += size
    project_bytes = total - fixture_bytes - port_bytes
    unreferenced_tests.sort(reverse=True)
    return dict(
        tracked_files=len(names),
        project_bytes=project_bytes,
        project_limit=MAX_TOTAL,
        project_pct=round(project_bytes * 100 / MAX_TOTAL, 2),
        fixture_bytes=fixture_bytes,
        fixture_limit=MAX_FIXTURES,
        fixture_pct=round(fixture_bytes * 100 / MAX_FIXTURES, 2),
        port_bytes=port_bytes,
        port_limit=MAX_PORT,
        port_pct=round(port_bytes * 100 / MAX_PORT, 2),
        top_directories=[dict(directory=k, files=cnt, bytes=b)
                         for k, (cnt, b) in sorted(by_bucket.items(), key=lambda x: -x[1][1])[:15]],
        unreferenced_test_files=dict(
            count=len(unreferenced_tests),
            bytes=sum(s for s, _ in unreferenced_tests),
            top=[dict(path=n, bytes=s) for s, n in unreferenced_tests[:10]],
        ),
    )


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', help='Compare the working tree with a push or PR base')
    parser.add_argument('--budget-report', action='store_true', help='Print JSON budget breakdown')
    args = parser.parse_args()
    if args.base is not None:
        base = ci_base(args.base)
        if base:
            preserve(ROOT, base)
    names = subprocess.check_output(['git','ls-files','-z'],cwd=ROOT).decode().split('\0')[:-1]
    check(ROOT,names)
    if args.budget_report:
        print(json.dumps(budget_report(ROOT, names), indent=2))
