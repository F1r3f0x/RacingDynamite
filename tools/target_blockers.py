"""Join retained experiment evidence to the current smallest-first target view."""
from collections import defaultdict
from contextlib import contextmanager
from functools import cache
import hashlib
import json
from pathlib import Path
import re
import subprocess

from windows_tracking import inside


def attach_blockers(root, rows, extra_plans=(), artifacts=None, pin_rvas=None):
    by_rva = {row['rva']: row for row in rows}
    warnings = set()
    standalone_pins = defaultdict(set)
    checked = {}

    def pins(number):
        return artifacts is not None and (pin_rvas is None or number in pin_rvas)

    def relative(name):
        path = Path(name)
        if path.is_absolute():
            path = path.relative_to(root)
        return path.as_posix()

    @cache
    def evidence(name, expected):
        path = inside(root, name)
        with path.open('rb') as stream:
            if hashlib.file_digest(stream, 'sha256').hexdigest() != expected:
                raise ValueError('Changed evidence: ' + name)
            checked[name] = expected
            if path.suffix == '.json':
                stream.seek(0)
                return json.load(stream)
        return None

    @cache
    def changed_paths(tree):
        if not isinstance(tree, str) or not re.fullmatch(r'[0-9a-f]{40}|[0-9a-f]{64}', tree):
            return None
        diff = subprocess.run(['git', 'diff', '--no-ext-diff', '--no-renames', '--name-only',
                               '-z', tree, '--', 'decomp', 'tools'], cwd=root, capture_output=True)
        if diff.returncode:
            return None
        return set(diff.stdout.decode().split('\0')) | untracked()

    @cache
    def untracked():
        output = subprocess.check_output(['git', 'ls-files', '--others', '--exclude-standard',
                                          '-z', '--', 'decomp', 'tools'], cwd=root)
        return set(output.decode().split('\0'))

    def attach(number, reason, trigger, paths, tree, owners, reviewed_owner=None):
        row = by_rva.get(number)
        if not row:
            return
        changed = changed_paths(tree)
        relevant = None if changed is None else sorted(
            p for p in changed if p and (p in owners or p == row['owner'] or
                                        not p.startswith('decomp/src/') or Path(p).suffix == '.h'))
        owner_moved = reviewed_owner is not None and reviewed_owner != row['owner']
        status = 'unknown' if changed is None else 'unchanged'
        if owner_moved or relevant:
            status = 'changed'
        entry = dict(reason=reason, revisit_trigger=trigger, evidence=paths,
                     reviewed_tree=tree, owner_moved=owner_moved,
                     changed_inputs=relevant, input_status=status)
        items = row.setdefault('blockers', [])
        if entry not in items:
            items.append(entry)

        if pins(number):
            artifacts.update((name, checked[name]) for name in paths)

    def declared(plan, dep, plan_name):
        number = int(str(dep['rva']), 0)
        root_rva = int(str(plan['spec']['root_rva']), 0)
        if not {root_rva, number}.intersection(by_rva):
            return
        paths = [relative(name) for name in dep['evidence']]
        for name in paths:
            evidence(name, plan['artifacts'][name])
        for target in sorted({root_rva, number}):
            attach(target, dep['reason'], dep['revisit_trigger'], paths,
                   plan['baseline_snapshot']['tree'], plan['spec']['owners'])
        if pins(root_rva) or pins(number):
            artifacts[plan_name] = checked[plan_name]

    def earlier_target(earlier, scope_name):
        if not isinstance(earlier, dict) or not isinstance(earlier.get('blocker'), dict):
            return
        number = int(str(earlier['rva']), 0)
        if number not in by_rva:
            return
        blocker = earlier['blocker']
        record = relative(blocker['record'])
        if Path(record).match('build/*/blocker.json'):
            standalone_pins[record].add(blocker['record_sha256'])
        source = evidence(record, blocker['record_sha256'])
        if Path(record).match('build/*/blocker.json') and isinstance(source, dict) and isinstance(source.get('evidence'), dict):
            # Read it once from its own reviewed owner and backing files below.
            return
        if pins(number):
            artifacts[scope_name] = checked[scope_name]
        snapshot = (source.get('candidate_snapshot') or source.get('diagnostic_candidate')) if isinstance(source, dict) else None
        tree = snapshot.get('tree') if isinstance(snapshot, dict) else None
        if not tree and isinstance(source, dict):
            tree = source.get('baseline_commit')
        attach(number, blocker['reason'], blocker['revisit_trigger'], [record], tree,
               [earlier['owner']], earlier['owner'])

    def ordering_scope(scope, name):
        if not isinstance(scope, dict):
            return
        fields = ('earlier_targets', 'earlier_blockers', 'additional_smaller_blockers',
                  'smaller_blockers', 'new_smaller_blockers')
        for field in fields:
            for row in scope.get(field, []):
                if not isinstance(row, dict):
                    continue
                with reading(name):
                    if isinstance(row.get('blocker'), dict):
                        earlier_target(row, name)
                        continue
                    trigger = row.get('retry') or row.get('revisit')
                    if not trigger or not row.get('reason'):
                        continue
                    # The plan authenticates this scope, including its recorded
                    # rationale. Avoid promoting unbound linked files to evidence.
                    for value in row.get('rvas', [row.get('rva')]):
                        attach(int(str(value), 0), row['reason'], trigger, [name],
                               scope.get('baseline_commit'), [])

    @contextmanager
    def reading(name):
        # An interrupted local experiment must not hide independent evidence.
        try:
            yield
        except (OSError, ValueError, KeyError, TypeError) as exc:
            warnings.add(f'{name}: {exc}')

    plans = set((root / 'build').glob('*/plan.json'))
    for supplied in extra_plans:
        path = inside(root, relative(supplied))
        if not path.is_relative_to(root / 'build') or not path.is_file():
            raise ValueError('Expected retained blocker plan under build/: ' + str(supplied))
        plans.add(path)
    for path in sorted(plans):
        with reading(path.relative_to(root)):
            plan_name = relative(path)
            payload = inside(root, plan_name).read_bytes()
            plan = json.loads(payload)
            if not isinstance(plan, dict) or plan.get('kind') != 'experiment_plan':
                continue
            checked[plan_name] = hashlib.sha256(payload).hexdigest()
            if not isinstance(plan['artifacts'], dict):
                raise ValueError('Expected an experiment artifact map')
            for name, pin in plan['artifacts'].items():
                if Path(name).match('build/*/blocker.json'):
                    standalone_pins[name].add(pin)
            for dep in plan['spec']['dependencies']:
                with reading(path.relative_to(root)):
                    declared(plan, dep, plan_name)
            for supplied in plan['spec']['ordering_evidence']:
                if Path(supplied).suffix != '.json':
                    continue
                with reading(supplied):
                    name = relative(supplied)
                    scope = evidence(name, plan['artifacts'][name])
                    ordering_scope(scope, name)
    records = {relative(path) for path in (root / 'build').glob('*/blocker.json')}
    for name in sorted(records | standalone_pins.keys()):
        with reading(name):
            payload = inside(root, name).read_bytes()
            record = json.loads(payload)
            digest = hashlib.sha256(payload).hexdigest()
            if standalone_pins[name] and standalone_pins[name] != {digest}:
                raise ValueError('Changed evidence: ' + name)
            if not isinstance(record, dict):
                raise ValueError('Expected a blocker record')
            number = int(str(record['rva']), 0)
            if number not in by_rva:
                continue
            backing = record['evidence']
            if not isinstance(backing, dict) or not backing:
                raise ValueError('Expected hash-bound blocker evidence')
            for field in ('reason', 'revisit_trigger', 'owner'):
                if not isinstance(record[field], str) or not record[field].strip():
                    raise ValueError('Missing blocker ' + field)
            for linked, expected in backing.items():
                evidence(relative(linked), expected)
            checked[name] = digest
            snapshot = record.get('candidate_snapshot', record.get('diagnostic_candidate'))
            if snapshot is not None and not isinstance(snapshot, dict):
                raise ValueError('Invalid blocker source snapshot')
            tree = (snapshot or {}).get('tree') or record.get('baseline_commit')
            attach(number, record['reason'], record['revisit_trigger'], [name], tree,
                   [record['owner']], record['owner'])
            if pins(number):
                artifacts.update((relative(linked), expected) for linked, expected in backing.items())
    return sorted(warnings)
