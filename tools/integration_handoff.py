"""Retain verified, assembly-free discoveries separately from production acceptance."""
import json
import os
from pathlib import Path
import subprocess
import tempfile

from experiment_review import digest, read, relative, source_snapshot, verify_artifacts
from source_forms import regressed_forms
from windows_tracking import inside, sha


def exact_candidate(report):
    if not report['experiment_valid']:
        return None
    return next((f for f in report['candidate_functions']
                 if f['rva'] == report['root_rva'] and f['state'] == 'relocation_match'
                 and f.get('implementation', {}).get('form') == 'c'), None)


def describe(root, report, plan):
    target = exact_candidate(report)
    if target is None:
        return None
    baseline_file = str(Path(plan['baseline_manifest']).with_name('comparison.json'))
    candidate_file = str(Path(report['candidate_manifest']).with_name('comparison.json'))
    for name, pins in ((baseline_file, plan['artifacts']), (candidate_file, report['artifacts'])):
        if digest(root, name) != pins[name]:
            raise ValueError('Changed integration comparison: ' + name)
    baseline = read(root, baseline_file)
    before = {f['rva']: f for f in baseline['functions']}
    if before[target['rva']]['state'] != 'different':
        return None
    comparison = read(root, candidate_file)
    after = {f['rva']: f for f in comparison['functions']}
    if (after.get(target['rva']) != target or set(after) != set(plan['owner_rvas'])
            or not after.keys() <= before.keys()
            or comparison['target_sha256'] != baseline['target_sha256']):
        raise ValueError('Inconsistent complete-owner integration comparison')
    protected = {n: before[n] for n in after if before[n]['state'] == 'relocation_match'}
    weakened = regressed_forms({n: f['implementation'] for n, f in protected.items()},
                               {n: after[n]['implementation'] for n in protected})
    losses = []
    for n in sorted(protected):
        f = after[n]
        if f['state'] != 'relocation_match' or n in weakened:
            losses.append(dict(rva=n, symbol=f['symbol'], state=f['state'], reason=f['reason'],
                               production_form=protected[n]['implementation']['form'],
                               candidate_form=f['implementation']['form']))
    return dict(status='function matched; integration pending', target=target,
                candidate_snapshot=report['candidate_snapshot'],
                parent_candidate=dict(manifest=report['candidate_manifest'],
                                      source_ref=report['candidate_snapshot']['ref']),
                baseline_snapshot=plan['baseline_snapshot'], protected_count=len(protected),
                regressions=losses, numeric_binding_conflicts=report.get('numeric_binding_conflicts', []),
                owners=plan['spec']['owners'], ownership_moves=plan['spec'].get('ownership_moves', []),
                accepted_progress=None)


def publish(root, path, review_hash, number):
    # A content-addressed locator also works for custom review names. Readers
    # rederive the handoff from the bound comparison and reachable source tree.
    directory = inside(root, 'build/integration/' + hex(number))
    data = json.dumps(dict(review=relative(root, path), sha256=review_hash), sort_keys=True)
    replace_locator(directory / (sha(data.encode()) + '.json'), data)


def replace_locator(dest, data):
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=dest.parent, delete=False, mode='w', encoding='utf-8') as f:
        f.write(data)
    try:
        os.replace(f.name, dest)
    finally:
        Path(f.name).unlink(missing_ok=True)


def partial_parent(root, number, locator):
    name = locator['review']
    payload = inside(root, name).read_bytes()
    if sha(payload) != locator['sha256']:
        raise ValueError('Changed continuation review: ' + name)
    report = json.loads(payload)
    if (report['kind'] != 'experiment_review' or report['root_rva'] != number
            or not report['experiment_valid']):
        raise ValueError('Expected a valid reviewed partial for ' + hex(number))
    verify_artifacts(root, report['artifacts'])
    manifest = report['candidate_manifest']
    comparison_name = str(Path(manifest).with_name('comparison.json'))
    comparison = read(root, comparison_name)
    if (digest(root, comparison_name) != report['artifacts'][comparison_name]
            or comparison['target_sha256'] != read(root, 'decomp/target.json')['sha256'].lower()
            or comparison['functions'] != report['candidate_functions']):
        raise ValueError('Unverified continuation comparison')
    target = next((f for f in comparison['functions'] if f['rva'] == number), None)
    if not target or target['state'] != 'different':
        raise ValueError('Continuation requires a differing root')
    verify_artifacts(root, comparison['artifacts'])
    if digest(root, manifest) != comparison['artifacts'][manifest]:
        raise ValueError('Unbound continuation manifest')
    snapshot = report['candidate_snapshot']
    if source_snapshot(root, snapshot['ref'], read(root, manifest)['inputs']) != snapshot:
        raise ValueError('Continuation source ref changed')
    return dict(review=name, review_sha256=locator['sha256'], candidate_snapshot=snapshot,
                parent_candidate=dict(manifest=manifest, source_ref=snapshot['ref']),
                status='partial', accepted_progress=None)


def select_continuation(root, path):
    name = relative(root, path)
    number = read(root, name)['root_rva']
    locator = dict(review=name, sha256=digest(root, name))
    entry = partial_parent(root, number, locator)
    dest = inside(root, 'build/continuations/' + hex(number) + '.json')
    replace_locator(dest, json.dumps(locator, sort_keys=True))
    return entry


def attach(root, rows, artifacts=None, pin_rvas=None):
    warnings = []
    for row in rows:
        if row['state'] != 'different':
            continue
        selected = inside(root, 'build/continuations/' + hex(row['rva']) + '.json')
        if selected.is_file():
            try:
                row['continuation'] = partial_parent(root, row['rva'], json.loads(selected.read_bytes()))
            except (OSError, ValueError, KeyError, TypeError, subprocess.CalledProcessError) as exc:
                row['continuation_error'] = str(exc)
                warnings.append(f'{relative(root, selected)}: {exc}')
        directory = root / 'build/integration' / hex(row['rva'])
        handoffs = []
        for path in sorted(directory.glob('*.json')):
            try:
                pointer = inside(root, relative(root, path)).read_bytes()
                if path.stem != sha(pointer):
                    raise ValueError('Changed integration locator')
                loc = json.loads(pointer)
                name = loc['review']
                if digest(root, name) != loc['sha256']:
                    raise ValueError('Changed integration review: ' + name)
                report = read(root, name)
                if report['kind'] != 'experiment_review' or report['root_rva'] != row['rva']:
                    raise ValueError('Wrong integration review')
                verify_artifacts(root, report['artifacts'])
                plan = read(root, report['plan'])
                if digest(root, report['plan']) != report['artifacts'][report['plan']]:
                    raise ValueError('Unbound integration plan')
                entry = describe(root, report, plan)
                if entry is None or entry['target']['original_size'] != row['original_bytes']:
                    raise ValueError('Missing exact assembly-free result for this extent')
                bound_image = read(root, Path(report['candidate_manifest']).with_name('comparison.json'))['target_sha256']
                if bound_image != read(root, 'decomp/target.json')['sha256'].lower():
                    raise ValueError('Integration candidate used a different original image')
                mf = read(root, report['candidate_manifest'])
                snap = entry['candidate_snapshot']
                if source_snapshot(root, snap['ref'], mf['inputs']) != snap:
                    raise ValueError('Integration source ref changed')
                entry['review'] = name
                handoffs.append(entry)
                if artifacts is not None and (pin_rvas is None or row['rva'] in pin_rvas):
                    artifacts.update(report['artifacts'])
                    base = str(Path(plan['baseline_manifest']).with_name('comparison.json'))
                    artifacts.update({base: plan['artifacts'][base], name: loc['sha256'],
                                      relative(root, path): path.stem})
            except (OSError, ValueError, KeyError, TypeError, subprocess.CalledProcessError) as exc:
                warnings.append(f'{relative(root, path)}: {exc}')
        if handoffs:
            row['integration_candidates'] = sorted(handoffs, key=lambda e: (
                -e['protected_count'], len(e['regressions']), len(e['numeric_binding_conflicts']), e['review']))
    return warnings
