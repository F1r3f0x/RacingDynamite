"""Predeclared, artifact-bound experiments; diagnostics never grant acceptance."""
from collections import defaultdict
from functools import cache
from io import BytesIO
import json
from pathlib import Path
import subprocess

from linked_code import function_symbols
from numeric_bindings import original_reader, review_bindings
from matching_build import build, input_hashes, windows_path
from matching_core import Coff, sha
from windows_tracking import canonical, connect, inside, inventory, supplied_by_runtime


def relative(root, path):
    path = Path(path)
    resolved = (root / path).resolve()
    if not resolved.is_relative_to(root.resolve()):
        raise ValueError('Experiment artifact must remain inside checkout')
    return resolved.relative_to(root.resolve()).as_posix()


def read(root, path):
    return json.loads(inside(root, relative(root, path)).read_text())


def digest(root, path):
    return sha(inside(root, relative(root, path)).read_bytes())


def new_output(root, output):
    name = relative(root, output)
    if not name.startswith('build/'):
        raise ValueError('Experiment receipts belong under build/')
    path = inside(root, name)
    if path.exists():
        raise ValueError('Experiment receipt already exists: ' + name)
    return path


def retain(root, output, value):
    path = new_output(root, output)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('x', encoding='utf-8', newline='\n') as stream:
        stream.write(json.dumps(value, indent=2, sort_keys=True) + '\n')
    return relative(root, path)


def verify_artifacts(root, artifacts):
    if not artifacts:
        raise ValueError('Missing experiment artifacts')
    for name, expected in artifacts.items():
        if digest(root, name) != expected:
            raise ValueError('Changed experiment artifact: ' + name)


def source_snapshot(root, ref, inputs):
    """Require a retained candidate ref and verify every source-closure byte."""
    if not isinstance(ref, str) or not ref.startswith('refs/candidates/'):
        raise ValueError('Use an immutable refs/candidates/ source snapshot')
    if not inputs:
        raise ValueError('Source snapshot requires a nonempty input closure')
    tree = subprocess.check_output(['git', '-C', str(root), 'rev-parse', '--verify',
                                    ref + '^{tree}'], text=True).strip()
    names = sorted(inputs)
    for name in names:
        inside(root, name)
        if '\n' in name or '\r' in name:
            raise ValueError('Invalid source snapshot path')
    query = ''.join(tree + ':' + name + '\n' for name in names).encode()
    output = subprocess.check_output(['git', '-C', str(root), 'cat-file', '--batch'], input=query)
    stream = BytesIO(output)
    for name in names:
        header = stream.readline().split()
        if len(header) != 3 or header[1] != b'blob':
            raise ValueError('Missing source snapshot blob: ' + name)
        data = stream.read(int(header[2]))
        if stream.read(1) != b'\n' or sha(data) != inputs[name]:
            raise ValueError('Source snapshot differs: ' + name)
    if stream.read():
        raise ValueError('Unexpected source snapshot output')
    return dict(ref=ref, tree=tree)


def rva(value):
    number = int(value, 0) if isinstance(value, str) else value
    if type(number) is not int or not 0 < number <= 0xffffffff:
        raise ValueError('Invalid experiment RVA')
    return number


def nonempty(value, label):
    if not isinstance(value, str) or not value.strip():
        raise ValueError('Missing ' + label)


def string_list(value, label, allow_empty=False):
    if (not isinstance(value, list) or (not value and not allow_empty) or
            any(not isinstance(v, str) or not v.strip() for v in value) or
            len(set(value)) != len(value)):
        raise ValueError('Expected unique string list: ' + label)


def validate_spec(spec):
    if spec['schema_version'] != 1:
        raise ValueError('Unsupported experiment schema')
    rva(spec['root_rva'])
    nonempty(spec['hypothesis'], 'hypothesis')
    for field in ('owners', 'evidence', 'ordering_evidence'):
        string_list(spec[field], field)
    string_list(spec['allowed_input_changes'], 'allowed input changes', allow_empty=True)
    first, prediction, context = spec['first_mismatch'], spec['prediction'], spec['compiler_context']
    rva(first['rva']); nonempty(first['description'], 'first mismatch')
    rva(prediction['rva']); nonempty(prediction['description'], 'predicted instruction or allocation')
    if prediction['kind'] not in ('match', 'code_changes', 'code_identical'):
        raise ValueError('Unsupported prediction kind')
    if context['frontend'] not in ('C', 'C++'):
        raise ValueError('Explicit frontend required')
    nonempty(context['linkage'], 'linkage hypothesis')
    if context['historical_language_confidence'] not in ('unknown', 'inferred', 'confirmed'):
        raise ValueError('Invalid historical language confidence')
    string_list(context['assumptions'], 'compiler/type/ownership assumptions')
    string_list(context['calibration_evidence'], 'calibration evidence')
    string_list(context.get('language_evidence', []), 'language evidence', allow_empty=True)
    if context['historical_language_confidence'] != 'unknown' and not context.get('language_evidence'):
        raise ValueError('Historical language confidence requires separate evidence')
    if not isinstance(spec['dependencies'], list):
        raise ValueError('Dependencies must be a list')
    for dependency in spec['dependencies']:
        rva(dependency['rva'])
        nonempty(dependency['reason'], 'dependency reason')
        nonempty(dependency['revisit_trigger'], 'dependency revisit trigger')
        string_list(dependency['evidence'], 'dependency evidence')
    if 'parent_candidate' in spec:
        parent = spec['parent_candidate']
        if not isinstance(parent, dict) or set(parent) != {'manifest', 'source_ref'}:
            raise ValueError('A parent candidate requires a build manifest and source_ref')
        for field in ('manifest', 'source_ref'):
            nonempty(parent[field], 'parent candidate ' + field)
    moves = spec.get('ownership_moves', [])
    if not isinstance(moves, list):
        raise ValueError('Expected a list of predeclared ownership moves')
    moved = set()
    for move in moves:
        number = rva(move['rva'])
        if (number in moved or move['from'] == move['to'] or
                not {move['from'], move['to']} <= set(spec['owners'])):
            raise ValueError('Ownership moves require a unique RVA and both distinct complete owners')
        moved.add(number)
    abi = spec.get('private_abi')
    if abi is not None:
        for field in ('inputs', 'outputs', 'live_flags', 'continuation',
                      'minimum_assembly_boundary', 'high_level_scope', 'revisit_trigger'):
            nonempty(abi[field], 'private ABI ' + field)
        string_list(abi['positive_evidence'], 'positive binary/caller evidence')


def evidence_paths(spec):
    context = spec['compiler_context']
    paths = spec['evidence'] + spec['ordering_evidence'] + context['calibration_evidence']
    paths += context.get('language_evidence', [])
    for dependency in spec['dependencies']:
        paths += dependency['evidence']
    if spec.get('private_abi'):
        paths += spec['private_abi']['positive_evidence']
    return sorted(set(paths))


def bind_ordering_records(root, spec, artifacts):
    # A captured targets listing records the ranking. Explicit skip records
    # used as evidence for this decision remain live integrity requirements.
    records = {relative(root, p) for p in evidence_paths(spec)
               if Path(p).match('build/*/blocker.json')}
    for name in spec['ordering_evidence']:
        if Path(name).suffix != '.json':
            continue
        scope = read(root, name)
        if not isinstance(scope, dict):
            continue
        for field in ('earlier_targets', 'earlier_blockers', 'additional_smaller_blockers',
                      'smaller_blockers', 'new_smaller_blockers'):
            for row in scope.get(field, []):
                blocker = row.get('blocker') if isinstance(row, dict) else None
                if isinstance(blocker, dict):
                    path = relative(root, blocker['record'])
                    verify_artifacts(root, {path: blocker['record_sha256']})
                    artifacts[path] = blocker['record_sha256']
                    records.add(path)
    for path in records:
        if Path(path).match('build/*/blocker.json'):
            backing = read(root, path)['evidence']
            verify_artifacts(root, backing)
            artifacts.update(backing)


def build_artifacts(root, manifest_path, owners):
    manifest = read(root, manifest_path)
    artifacts = {relative(root, manifest_path): digest(root, manifest_path)}
    for source in owners:
        item = manifest['objects'][source]
        if item['exit_code'] or not item['sha256'] or item.get('producer_kind') == 'vendor_archive':
            raise ValueError('Baseline requires a compiled complete game owner: ' + source)
        if digest(root, item['object']) != item['sha256']:
            raise ValueError('Object hash differs: ' + source)
        command = item['command']
        if (not command or command[-1] != windows_path(root / source) or
                '/Fo' + windows_path(root / item['object']) not in command or
                len([f for f in command if f.upper() in ('/TC', '/TP')]) != 1):
            raise ValueError('Command does not describe the complete production owner: ' + source)
        for field in ('object', 'log'):
            artifacts[item[field]] = digest(root, item[field])
    comparison = Path(manifest_path).with_name('comparison.json')
    report = read(root, comparison)
    if report['inputs'] != manifest['inputs']:
        raise ValueError('Comparison inputs differ from build')
    verify_artifacts(root, report['artifacts'])
    if report['artifacts'].get(relative(root, manifest_path)) != digest(root, manifest_path):
        raise ValueError('Comparison does not bind this manifest')
    artifacts.update(report['artifacts'])
    artifacts[relative(root, comparison)] = digest(root, comparison)
    return manifest, report, artifacts


def inventory_digest(functions):
    return sha(json.dumps(functions, sort_keys=True).encode())


def moved_inventory(root, functions, moves):
    """Predict only the declared source_path and its tracking module_id."""
    rows = {fn['rva']: fn for fn in functions}
    with connect(root) as db:
        for move in moves:
            number = rva(move['rva'])
            if number not in rows or rows[number]['source_path'] != move['from']:
                raise ValueError('Ownership move disagrees with baseline at ' + hex(number))
            module = db.execute('SELECT id FROM modules WHERE name=? AND source_path=?',
                                (Path(move['to']).name, move['to'])).fetchone()
            if module is None:
                raise ValueError('Missing destination tracking module: ' + move['to'])
            rows[number] = dict(rows[number], source_path=move['to'], module_id=module['id'])
    return list(rows.values())


def bind_tracking(root, snapshot):
    from port_records import bootstrap
    bootstrap(root)
    names = subprocess.check_output(['git', 'ls-tree', '-r', '--name-only', snapshot['tree'],
                                     '--', 'tracking/records'], cwd=root).decode().splitlines()
    actual = sorted(p.relative_to(root).as_posix() for p in (root/'tracking/records').rglob('*.jsonl'))
    if not actual or actual != sorted(names):
        raise ValueError('Frozen source tree does not contain the reviewed tracking records')
    for name in actual:
        expected = subprocess.check_output(['git','rev-parse',snapshot['tree'] + ':' + name], cwd=root)
        if subprocess.check_output(['git','hash-object','--',name], cwd=root) != expected:
            raise ValueError('Frozen tracking record differs: ' + name)


def freeze_parent(root, spec, functions, candidate_functions, owner_rvas, target_sha256, artifacts, integration=None):
    from shared_code_suffix import function_parts
    declared = spec['parent_candidate']
    name = relative(root, declared['manifest'])
    manifest, comparison, pins = build_artifacts(root, name, spec['owners'])
    if comparison['target_sha256'] != target_sha256:
        raise ValueError('Parent comparison used a different original executable')
    snapshot = source_snapshot(root, declared['source_ref'], manifest['inputs'])
    if comparison['inventory_sha256'] == sha(canonical(functions).encode()):
        rows = functions
    elif comparison['inventory_sha256'] == sha(canonical(candidate_functions).encode()):
        rows = candidate_functions
    elif integration:
        rows = moved_inventory(root, functions, integration['ownership_moves'])
        if comparison['inventory_sha256'] != sha(canonical(rows).encode()):
            raise ValueError('Integration parent has a different function inventory')
    else:
        raise ValueError('Parent comparison has a different function inventory')
    states = {f['rva']: f['state'] for f in comparison['functions']}
    if not set(owner_rvas) <= states.keys():
        raise ValueError('Parent comparison omits planned owner functions')
    number = rva(spec['prediction']['rva'])
    fn = next(f for f in rows if f['rva'] == number)
    config_name = 'decomp/matching.json'
    raw = subprocess.check_output(['git', 'show', snapshot['tree'] + ':' + config_name], cwd=root)
    if sha(raw) != manifest['inputs'][config_name]:
        raise ValueError('Parent source snapshot does not bind the object mapping')
    item = manifest['objects'][fn['source_path']]
    obj = Coff(inside(root, item['object']).read_bytes())
    parts = {}
    for symbol, region, _ in function_parts(fn, rows, json.loads(raw)):
        obj.function(symbol)  # The parent must contain every complete contribution.
        parts[symbol] = region
    artifacts.update(pins)
    return dict(manifest=name, snapshot=snapshot, owner=fn['source_path'], parts=parts,
                state=states[number], object=item['object'], object_sha256=item['sha256'])


def check_parent_snapshot(root, parent):
    inputs = read(root, parent['manifest'])['inputs']
    if source_snapshot(root, parent['snapshot']['ref'], inputs) != parent['snapshot']:
        raise ValueError('Parent candidate source ref changed')
    return inputs


def freeze_parent_control(root, parent, baseline_inputs, spec, control_path, artifacts):
    historical = read(root, parent['manifest'])
    old = historical['inputs']
    allowed = spec['allowed_input_changes']
    inherited = {name: {'parent': old.get(name), 'production': baseline_inputs.get(name)}
                 for name in sorted(old.keys() | baseline_inputs.keys())
                 if name not in allowed and old.get(name) != baseline_inputs.get(name)}
    if not inherited and control_path is None:
        return None
    if control_path is None:
        raise ValueError(f"Parent {parent['snapshot']['tree']} needs an unchanged-parent build "
                         f"with --parent-control for inherited inputs: {', '.join(inherited)}")
    if inherited.keys() & set(spec['owners']):
        raise ValueError('Unchanged-parent control must retain every planned owner source')
    # Reproduce the historical candidate, changing only the frozen background inputs.
    expected = {name: value for name, value in old.items() if name not in inherited}
    expected.update({name: pin['production'] for name, pin in inherited.items() if pin['production'] is not None})
    control, report, pins = build_artifacts(root, control_path, spec['owners'])
    if control['inputs'] != expected:
        raise ValueError('Unchanged-parent control has the wrong input closure')
    if (control['toolchain_lock'] != historical['toolchain_lock'] or
            report['target_sha256'] != read(root, Path(parent['manifest']).with_name('comparison.json'))['target_sha256']):
        raise ValueError('Unchanged-parent control uses a different toolchain or original')
    counts = {}
    for owner in spec['owners']:
        previous, current = historical['objects'][owner], control['objects'][owner]
        def command(item):
            output = '/Fo' + windows_path(root / item['object'])
            return [arg for arg in item['command'] if arg != output]
        if command(previous) != command(current):
            raise ValueError('Unchanged-parent compiler command differs: ' + owner)
        delta = object_delta(Coff(inside(root, previous['object']).read_bytes()),
                             Coff(inside(root, current['object']).read_bytes()))
        identical = all(row['references_identical'] and row['effective_signature_identical']
                        for row in delta['functions'])
        if (not identical or delta['added_functions'] or delta['removed_functions'] or
                not all(delta[k] for k in ('raw_data_identical', 'raw_frames_identical', 'raw_public_identities_identical'))):
            raise ValueError('Unchanged-parent control differs in complete owner: ' + owner)
        counts[owner] = len(delta['functions'])
    artifacts.update(pins)
    return dict(manifest=relative(root, control_path), inherited_inputs=inherited, compared_functions=counts)


def prepare(root, spec_path, baseline_path, baseline_ref, output, *, nonmatching_only=True, blocker_plans=(), parent_control=None):
    from workflow import target_view
    new_output(root, output)
    spec = read(root, spec_path)
    validate_spec(spec)
    functions = inventory(root)
    selected = [f for f in functions if f.get('source_path') in spec['owners']
                and f['analysis_stage'] == 'reconstructed' and not supplied_by_runtime(f)]
    known = {f['rva']: f for f in selected}
    requested = {rva(spec['root_rva']), rva(spec['first_mismatch']['rva']), rva(spec['prediction']['rva'])}
    requested.update(rva(d['rva']) for d in spec['dependencies'])
    moves = spec.get('ownership_moves', [])
    requested.update(rva(move['rva']) for move in moves)
    if not requested <= known.keys() or {f['source_path'] for f in selected} != set(spec['owners']):
        raise ValueError('Experiment requires complete inventoried game owners and RVAs')
    for name in spec['allowed_input_changes']:
        inside(root, name)
    manifest, comparison, artifacts = build_artifacts(root, baseline_path, spec['owners'])
    if manifest['inputs'] != input_hashes(root):
        raise ValueError('Rebuild the current baseline before planning an experiment')
    if not known.keys() <= {f['rva'] for f in comparison['functions']}:
        raise ValueError('Baseline comparison omits owner functions')
    snapshot = source_snapshot(root, baseline_ref, manifest['inputs'])
    paths = evidence_paths(spec) + [relative(root, spec_path)]
    artifacts.update({relative(root, p): digest(root, p) for p in paths})
    bind_ordering_records(root, spec, artifacts)
    order = target_view(root, nonmatching_only=nonmatching_only, blocker_plans=blocker_plans,
                        artifacts=artifacts, pin_rvas=requested, require_fresh=True)
    plan = dict(schema_version=1, kind='experiment_plan', spec=spec,
                baseline_manifest=relative(root, baseline_path), baseline_snapshot=snapshot,
                baseline_inputs=manifest['inputs'], owner_rvas=sorted(known),
                inventory_sha256=inventory_digest(functions),
                target_order=order, artifacts=artifacts,
                limits='Predeclared hypothesis, not an approval, new match or assembly exception')
    row = next((r for r in order.get('ranked', []) if r['rva'] == rva(spec['root_rva'])), {})
    pending = row.get('integration_candidates', [])
    integration = None
    if pending:
        parent_ref = spec.get('parent_candidate', pending[0]['parent_candidate'])['source_ref']
        integration = next((entry for entry in pending if entry['candidate_snapshot']['ref'] == parent_ref), None)
        if integration is None:
            raise ValueError('Integration follow-up requires a retained exact parent for this RVA')
        if not set(integration['owners']) <= set(spec['owners']):
            raise ValueError('Integration follow-up must compare all previously affected owners')
        spec.setdefault('parent_candidate', integration['parent_candidate'])
        plan['integration_parent'] = integration
    elif 'parent_candidate' not in spec:
        if 'continuation_error' in row:
            raise ValueError('Cannot resume selected partial: ' + row['continuation_error'])
        if 'continuation' in row:
            entry = row['continuation']
            spec['parent_candidate'] = entry['parent_candidate']
            artifacts[entry['review']] = entry['review_sha256']
            plan['continuation'] = entry
    candidate_functions = functions
    if moves:
        if comparison['inventory_sha256'] != sha(canonical(functions).encode()):
            raise ValueError('Baseline comparison inventory differs from the ownership plan')
        bind_tracking(root, snapshot)
        candidate_functions = moved_inventory(root, functions, moves)
        plan['candidate_inventory_sha256'] = inventory_digest(candidate_functions)
    if 'parent_candidate' in spec:
        plan['parent_candidate'] = freeze_parent(root, spec, functions, candidate_functions, known,
                                                 comparison['target_sha256'], artifacts, integration)
    if plan.get('continuation') and plan['parent_candidate']['snapshot'] != plan['continuation']['candidate_snapshot']:
        raise ValueError('Selected partial source ref changed during planning')
    if 'parent_candidate' in plan:
        control = freeze_parent_control(root, plan['parent_candidate'], plan['baseline_inputs'], spec,
                                        parent_control, artifacts)
        if control:
            plan['parent_control'] = control
    elif parent_control is not None:
        raise ValueError('--parent-control requires a parent candidate')
    retain(root, output, plan)
    return plan


def changed_inputs(before, after, allowed):
    changed = sorted(k for k in before.keys() | after.keys() if before.get(k) != after.get(k))
    if set(changed) - set(allowed):
        raise ValueError('Undeclared input changes: ' + ', '.join(set(changed) - set(allowed)))
    return changed


def function_delta(before, after, name):
    a, ar = before.function(name)
    b, br = after.function(name)
    # Only the existing own-COMDAT LABEL rule can explain a private rename.
    al, bl = before.code_labels(name, 0), after.code_labels(name, 0)
    normalize = lambda refs, labels: [(o, ('local', labels[n]) if n in labels else ('symbol', n), k)
                                     for o, n, k in refs]
    same = a == b and normalize(ar, al) == normalize(br, bl)
    return dict(symbol=name, before_size=len(a), after_size=len(b),
                code_bytes_identical=a == b, references_identical=ar == br,
                own_label_renames_only=same and ar != br,
                effective_signature_identical=same,
                first_byte_difference=next((i for i in range(max(len(a), len(b)))
                                            if a[i:i+1] != b[i:i+1]), None),
                before_code_sha256=sha(a), after_code_sha256=sha(b),
                before_references=ar, after_references=br)


def object_delta(before, after):
    names = lambda c: {s['name'] for s in function_symbols(c)}
    a, b = names(before), names(after)
    rows = [function_delta(before, after, n) for n in sorted(a & b)]
    def frames(c):
        return sorted((tuple(s['relocations']), s['data'].hex()) for i, s in enumerate(c.sections)
                      if c.take(20 + i * 40, 8) == b'.debug$F')
    def data(c):
        return [(c.take(20 + i * 40, 8).hex(), s['flags'], s['size'], s['data'].hex(), s['relocations'])
                for i, s in enumerate(c.sections)
                if not s['flags'] & 0x20 and not c.take(20 + i * 40, 8).startswith(b'.debug')]
    def publics(c):
        return sorted((s['name'], s['value'], s['section'], s['type'], s['storage'])
                      for s in c.symbols.values() if s['storage'] == 2)
    return dict(functions=rows, added_functions=sorted(b-a), removed_functions=sorted(a-b),
                raw_frames_identical=frames(before) == frames(after),
                raw_data_identical=data(before) == data(after),
                raw_public_identities_identical=publics(before) == publics(after),
                before_frames=frames(before), after_frames=frames(after),
                limits='Raw section ordinals/private data references may differ; no data/public/frame waiver is inferred')


def review_ownership_moves(moves, functions, config, deltas, baseline_objects, candidate_objects):
    from shared_code_suffix import function_parts
    by_rva = {fn['rva']: fn for fn in functions}
    diagnostics = []
    for move in moves:
        number = rva(move['rva'])
        old, new = move['from'], move['to']
        if deltas[old].get('compile_failed') or deltas[new].get('compile_failed'):
            continue
        changes = []
        for name, _, _ in function_parts(by_rva[number], functions, config):
            if name not in deltas[old]['removed_functions'] or name not in deltas[new]['added_functions']:
                raise ValueError('Declared move did not transfer the complete symbol: ' + name)
            changes.append(function_delta(baseline_objects[old], candidate_objects[new], name))
        diagnostics.append(dict(rva=number, before_owner=old, after_owner=new, functions=changes))
    return diagnostics


def prediction_result(prediction, before, after, deltas, functions, config, moved=()):
    from shared_code_suffix import function_parts
    number = rva(prediction['rva'])
    fn = next(f for f in functions if f['rva'] == number)
    if deltas[fn['source_path']].get('compile_failed'):
        return dict(rva=number, kind=prediction['kind'], met=None,
                    effective_signature_identical=None, before_state=before[number]['state'],
                    after_state=after[number]['state'], interpretation='Compilation failed; prediction not measured')
    parts = function_parts(fn, functions, config)
    rows = {f['symbol']: f for f in deltas[fn['source_path']]['functions']}
    for move in moved:
        if move['rva'] == number:
            rows.update((row['symbol'], row) for row in move['functions'])
    missing = [name for name, _, _ in parts if name not in rows]
    if missing:
        return dict(rva=number, kind=prediction['kind'], met=None,
                    effective_signature_identical=None, before_state=before[number]['state'],
                    after_state=after[number]['state'], missing_symbols=missing,
                    interpretation='Complete symbol identities unresolved; prediction not measured')
    same = all(rows[name]['effective_signature_identical'] for name, _, _ in parts)
    if prediction['kind'] == 'match':
        met = after[number]['state'] == 'relocation_match'
    else:
        met = same if prediction['kind'] == 'code_identical' else not same
    return dict(rva=number, kind=prediction['kind'], met=met, specific_prediction_confirmed=None,
                effective_signature_identical=same, before_state=before[number]['state'],
                after_state=after[number]['state'],
                interpretation='Identical output closes this predicted code-change hypothesis; it does not retire the function'
                if same and prediction['kind'] == 'code_changes' else 'Measured prediction only; human causal review remains required')


def compare_parent(parent, input_changes, root, trial, after, candidate_objects, functions, config):
    from shared_code_suffix import function_parts
    number = rva(trial['rva'])
    fn = next(f for f in functions if f['rva'] == number)
    owner = fn['source_path']
    current = candidate_objects.get(owner)
    changes = []
    if current is not None:
        payload = inside(root, parent['object']).read_bytes()
        if sha(payload) != parent['object_sha256']:
            raise ValueError('Parent object changed during comparison')
        previous = Coff(payload)
        parts = {name: region for name, region, _ in function_parts(fn, functions, config)}
        emitted = {symbol['name'] for symbol in function_symbols(current)}
        if parts == parent['parts'] and parts.keys() <= emitted:
            changes = [function_delta(previous, current, name) for name in parts]
    evidence = {owner: dict(functions=changes, compile_failed=current is None)}
    prediction = prediction_result(trial, {number: parent}, after, evidence, functions, config)
    prediction['reference'] = 'parent_candidate'
    return dict(**parent, input_changes=input_changes, functions=changes), prediction


def execute(root, plan_path, candidate_ref, output):
    from verify_matching import run
    new_output(root, output)
    plan = read(root, plan_path)
    if plan.get('kind') != 'experiment_plan':
        raise ValueError('Expected predeclared experiment plan')
    validate_spec(plan['spec'])
    verify_artifacts(root, plan['artifacts'])
    spec = plan['spec']; functions = inventory(root)
    moves = spec.get('ownership_moves', [])
    expected_inventory = plan['candidate_inventory_sha256'] if moves else plan['inventory_sha256']
    if inventory_digest(functions) != expected_inventory:
        raise ValueError('Inventory changed; replan the experiment')
    if source_snapshot(root, plan['baseline_snapshot']['ref'], plan['baseline_inputs']) != plan['baseline_snapshot']:
        raise ValueError('Baseline source ref changed')
    inputs = input_hashes(root)
    changed = changed_inputs(plan['baseline_inputs'], inputs, spec['allowed_input_changes'])
    parent = plan['parent_candidate'] if 'parent_candidate' in spec else None
    if parent:
        parent_inputs = check_parent_snapshot(root, parent)
        if 'parent_control' in plan:
            control = plan['parent_control']
            for name, pin in control['inherited_inputs'].items():
                if (name in spec['allowed_input_changes'] or pin['parent'] != parent_inputs.get(name)
                        or pin['production'] != inputs.get(name) or pin['production'] != plan['baseline_inputs'].get(name)):
                    raise ValueError('Changed inherited parent input: ' + name)
            parent_inputs = read(root, control['manifest'])['inputs']
        parent_changes = changed_inputs(parent_inputs, inputs, spec['allowed_input_changes'])
    snapshot = source_snapshot(root, candidate_ref, inputs)
    if moves:
        bind_tracking(root, snapshot)
    plan_hash = digest(root, plan_path)
    manifest_path = build(root, spec['owners'])
    manifest = read(root, manifest_path)
    if inputs != input_hashes(root) or plan_hash != digest(root, plan_path):
        raise ValueError('Inputs or prediction changed during experiment')
    comparison = run(root, plan['owner_rvas'], manifest_path, False)
    if inputs != input_hashes(root) or plan_hash != digest(root, plan_path):
        raise ValueError('Inputs or prediction changed during comparison')
    verify_artifacts(root, plan['artifacts'])
    if source_snapshot(root, candidate_ref, inputs) != snapshot:
        raise ValueError('Candidate source ref changed during experiment')
    baseline, old_comparison, artifacts = build_artifacts(root, plan['baseline_manifest'], spec['owners'])
    artifacts.update(comparison['artifacts'])
    artifacts[relative(root, manifest_path.with_name('comparison.json'))] = digest(root, manifest_path.with_name('comparison.json'))
    artifacts[relative(root, plan_path)] = plan_hash
    config = read(root, 'decomp/matching.json')
    original = cache(lambda: original_reader(root))
    deltas = {}
    conflicts = []
    baseline_objects, candidate_objects = {}, {}
    for source in spec['owners']:
        item = manifest['objects'][source]
        if item['exit_code'] or not item['sha256']:
            deltas[source] = dict(compile_failed=True, log=item['log'], functions=[])
        else:
            payload = inside(root, item['object']).read_bytes()
            if sha(payload) != item['sha256']:
                raise ValueError('Candidate object changed during experiment review: ' + source)
            candidate = Coff(payload)
            previous = Coff(inside(root, baseline['objects'][source]['object']).read_bytes())
            deltas[source] = object_delta(previous, candidate)
            candidate_objects[source] = candidate
            if moves:
                baseline_objects[source] = previous
            bindings = review_bindings(candidate, source, config, functions, original)
            deltas[source]['numeric_bindings'] = bindings
            for row in bindings:
                if row['status'] == 'contradicted':
                    conflicts.append(dict(owner=source, symbol=row['symbol'], mapped_va=row['mapped_va'],
                                          consumer_rvas=sorted({u['rva'] for u in row['consumers'] if u['rva'] is not None})))
    moved_diagnostics = []
    if moves:
        if comparison['inventory_sha256'] != sha(canonical(functions).encode()):
            raise ValueError('Candidate comparison inventory differs from the ownership plan')
        moved_diagnostics = review_ownership_moves(moves, functions, config, deltas, baseline_objects, candidate_objects)
        bind_tracking(root, snapshot)
        if inventory_digest(inventory(root)) != expected_inventory:
            raise ValueError('Inventory changed during ownership experiment')
    before = {f['rva']: f for f in old_comparison['functions']}
    after = {f['rva']: f for f in comparison['functions']}
    if set(after) != set(plan['owner_rvas']) or not after.keys() <= before.keys():
        raise ValueError('Comparison must cover the complete set of planned owner RVAs')
    protected = sorted(n for n in after if before[n]['state'] == 'relocation_match')
    lost = [n for n in protected if after[n]['state'] != 'relocation_match']
    trial = spec['prediction']
    if parent:
        parent_comparison, prediction = compare_parent(
            parent, parent_changes, root, trial, after, candidate_objects, functions, config)
        check_parent_snapshot(root, parent)
    else:
        prediction = prediction_result(trial, before, after, deltas, functions, config, moved_diagnostics)
        prediction['reference'] = 'production'
        parent_comparison = None
    frontend = lambda item: [f.upper() for f in item['command'] if f.upper() in ('/TC', '/TP')]
    expected = ['/TC'] if spec['compiler_context']['frontend'] == 'C' else ['/TP']
    actual = {s: frontend(manifest['objects'][s]) for s in spec['owners']}
    report = dict(schema_version=1, kind='experiment_review', root_rva=rva(spec['root_rva']),
                  plan=relative(root, plan_path), candidate_manifest=relative(root, manifest_path),
                  candidate_snapshot=snapshot, input_changes=changed, owner_diagnostics=deltas,
                  frontend_as_predicted=all(v == expected for v in actual.values()), actual_frontends=actual,
                  prediction=prediction, parent_comparison=parent_comparison,
                  production_regression=dict(baseline_manifest=plan['baseline_manifest'],
                                             baseline_snapshot=plan['baseline_snapshot'],
                                             protected_count=len(protected), regressed_rvas=lost),
                  ownership_moves=moved_diagnostics, numeric_binding_conflicts=conflicts,
                  owner_regressions=lost, candidate_functions=comparison['functions'],
                  declared_dependencies=spec['dependencies'], artifacts=artifacts,
                  accepted_progress=None, literal_executable_equality=False,
                  next_action='Resolve owner regressions' if lost else 'Independently review source/ABI/data/frames before full qualification',
                  limits='No DB writes, acceptance, source-form credit, exception approval, function retirement or scheduling changes')
    if 'parent_control' in plan:
        report['parent_control'] = plan['parent_control']
    report['experiment_valid'] = report['frontend_as_predicted'] and not any(d.get('compile_failed') for d in deltas.values())
    if parent and prediction['met'] is False and not lost:
        report['next_action'] = 'Record the rejected parent-candidate prediction before the next hypothesis'
    if not report['frontend_as_predicted']:
        report['prediction']['met'] = None
        report['prediction']['interpretation'] = 'Selected frontend differs from the plan; prediction not measured'
    if not report['experiment_valid'] or report['prediction']['met'] is None:
        report['next_action'] = 'Correct experiment setup or resolve symbol identities before drawing a code-generation conclusion'
    if conflicts:
        report['next_action'] = 'Review contradicted numeric bindings before qualification'
    if inputs != input_hashes(root) or plan_hash != digest(root, plan_path):
        raise ValueError('Inputs or plan changed during owner diagnostics')
    from integration_handoff import describe, publish
    handoff = describe(root, report, plan)
    if handoff:
        report['integration'] = handoff
        report['next_action'] = 'Retain exact function and review callers, shared data and affected owners'
    retain(root, output, report)
    if handoff:
        publish(root, output, digest(root, output), report['root_rva'])
    return report


def summarize(root, review_paths, output):
    from experiment_verdict import read_evidence, specific_hypothesis
    from integration_handoff import describe, publish
    new_output(root, output)
    grouped = defaultdict(set); reports = []
    for path in review_paths:
        name = relative(root, path)
        report, review_sha = read_evidence(root, name)
        if report.get('kind') != 'experiment_review':
            raise ValueError('Expected experiment review')
        verify_artifacts(root, report['artifacts'])
        plan = read(root, report['plan'])
        verify_artifacts(root, plan['artifacts'])
        manifest = read(root, report['candidate_manifest'])
        if 'parent_candidate' in plan:
            check_parent_snapshot(root, plan['parent_candidate'])
        for expected, inputs in ((plan['baseline_snapshot'], plan['baseline_inputs']),
                                 (report['candidate_snapshot'], manifest['inputs'])):
            if source_snapshot(root, expected['ref'], inputs) != expected:
                raise ValueError('Retained experiment source ref changed')
        if report['experiment_valid']:
            for number in report['owner_regressions']:
                grouped[number].add(report['root_rva'])
        handoff = describe(root, report, plan)
        if handoff:
            publish(root, name, review_sha, report['root_rva'])
        prediction = report['prediction']
        verdict = specific_hypothesis(root, name, review_sha, report, plan['spec']['prediction']['description'])
        identical = prediction['effective_signature_identical']
        code_changed = None if identical is None or prediction['met'] is None else not identical
        regression = report.get('production_regression')
        if regression is None:
            regression = dict(baseline_snapshot=plan['baseline_snapshot'], protected_count=None,
                              regressed_rvas=report['owner_regressions'])
        reports.append(dict(path=name, sha256=review_sha, root_rva=report['root_rva'],
                            experiment_valid=report['experiment_valid'], prediction=prediction, integration=handoff,
                            code_changed=code_changed, specific_hypothesis=verdict,
                            parent_snapshot=(report.get('parent_comparison') or {}).get('snapshot'),
                            production_regression=regression,
                            numeric_binding_conflicts=report.get('numeric_binding_conflicts')))
    summary = dict(schema_version=1, kind='experiment_summary', reviews=reports,
                   shared_owner_blockers=[dict(rva=n, affected_roots=sorted(roots)) for n, roots in sorted(grouped.items())],
                   accepted_progress=None,
                   limits='Dependency index of supplied evidence, not a queue; resolved blockers require fresh joint-owner proof')
    for row in reports:
        verify_artifacts(root, row['specific_hypothesis']['evidence'])
    retain(root, output, summary)
    return summary
