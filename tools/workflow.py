"""Byte-matching workflow. Partial progress is explicit; existing matches cannot regress."""
import argparse
from contextlib import closing
import json
import os
from pathlib import Path
import re
import shutil
import sqlite3
import subprocess
import sys
import tempfile
from matching_build import ROOT
from windows_tracking import audit, export, inventory, inside, supplied_by_runtime
from verify_matching import run

MATCHED={'relocation_match','exact_function'}


def matching_targets(data, *, nonmatching_only=False):
    """Read-only recovery order; matched assembly remains high-level work.

    Call with an audited snapshot, not an old dashboard. Unknown extents stay
    visible separately; neither rebuilt sizes nor stale proofs establish order.
    This view cannot grant assembly exceptions or certify full code coverage.
    """
    from windows_code_ranges import validate_ranges
    ranked, unranked = [], []
    for function in data['functions']:
        if supplied_by_runtime(function):
            continue
        matching = function.get('matching', {})
        state = matching.get('state', 'unreviewed') if matching.get('fresh') is True else 'unreviewed'
        form = function.get('implementation', {}).get('form', 'unknown')
        if state == 'relocation_match' and (nonmatching_only or form == 'c'):
            continue
        ranges = function.get('code_ranges', [])
        size = None
        if ranges:
            size = sum(r['byte_size'] for r in validate_ranges(function['rva'], ranges))
            if size != function.get('byte_size'):
                raise ValueError('Target code ranges disagree with function size')
        row = dict(rva=function['rva'], symbol=function['symbol_name'],
                   owner=function.get('source_path'), original_bytes=size,
                   state=state, form=form)
        if size is None:
            row['reason'] = 'Authenticate complete original code ranges before ranking'
            unranked.append(row)
        else:
            ranked.append(row)
    return dict(snapshot_id=data['snapshot_id'],
                scope='Nonmatching functions' if nonmatching_only else 'Unfinished C/C++ recovery, including matched assembly/hybrid',
                ranked=sorted(ranked, key=lambda row: (row['original_bytes'], row['rva'])),
                unranked=sorted(unranked, key=lambda row: row['rva']))


def target_view(root, *, nonmatching_only, limit=0, blocker_plans=(), artifacts=None, pin_rvas=None, require_fresh=False):
    if limit < 0:
        raise ValueError('Target limit must be nonnegative; zero shows all')
    result = matching_targets(audit(root), nonmatching_only=nonmatching_only)
    if nonmatching_only or require_fresh:
        unreviewed = [row for row in result['ranked'] + result['unranked'] if row['state'] == 'unreviewed']
        if unreviewed:
            raise ValueError(f'Production tracking has {len(unreviewed)} unreviewed target(s), including '
                             f"{unreviewed[0]['rva']:#x}. Refresh with workflow.py complete before planning.")
    result['ranked_total'] = len(result['ranked'])
    result['ranked'] = result['ranked'][:limit] if limit else result['ranked']
    from target_blockers import attach_blockers
    from integration_handoff import attach
    rows = result['ranked'] + result['unranked']
    result['blocker_warnings'] = (attach_blockers(root, rows, blocker_plans, artifacts, pin_rvas)
                                  + attach(root, rows, artifacts, pin_rvas))
    return result


def show_targets(root=ROOT, *, nonmatching_only=False, limit=None, as_json=False, blocker_plans=()):
    if limit is None:
        limit = 0 if nonmatching_only and as_json else 20
    result = target_view(root, nonmatching_only=nonmatching_only, limit=limit, blocker_plans=blocker_plans)
    if as_json:
        print(json.dumps(result, indent=2))
        return
    print(result['scope'])
    print(f"Snapshot: {result['snapshot_id']}; {result['ranked_total']} ranked; {len(result['unranked'])} unranked")
    print('Original bytes  RVA         State             Form      Owner / symbol')
    for row in result['ranked']:
        print(f"{row['original_bytes']:14}  {row['rva']:#010x}  {row['state']:17} {row['form']:9} {row['owner']} / {row['symbol']}")
        print_blockers(row)
    for row in result['unranked']:
        print(f"UNRANKED {row['rva']:#010x} {row['owner']} / {row['symbol']}: {row['reason']}")
        print_blockers(row)
    for warning in result['blocker_warnings']:
        print('Blocker evidence warning:', warning, file=sys.stderr)
    print('No completion claim; record blockers/dependencies before departing from this order.')


def print_blockers(row):
    if 'continuation' in row:
        print('  Selected partial parent:', row['continuation']['candidate_snapshot']['tree'])
    for entry in row.get('integration_candidates', []):
        print(' ', entry['status'], entry['candidate_snapshot']['ref'], entry['candidate_snapshot']['tree'])
        for loss in entry['regressions']:
            print(f"    {loss['rva']:#x} {loss['symbol']}: {loss['reason']} ({loss['production_form']} -> {loss['candidate_form']})")
        for conflict in entry['numeric_binding_conflicts']:
            print('    Numeric binding conflict:', conflict['symbol'], conflict['owner'])
    for item in row.get('blockers', []):
        print(f"  Blocker ({item['input_status']} inputs): {item['reason']}")
        print('  Revisit:', item['revisit_trigger'])
        print('  Evidence:', ', '.join(item['evidence']))


def git(root,*args):
    return subprocess.check_output(['git','-C',str(root),*args])


def protected(root, revision='HEAD', *, source_forms=False):
    import hashlib
    def record(name):
        if revision is None:
            return (root / name).read_bytes()
        return git(root, 'show', revision + ':' + name)
    payload = record('tracking/baseline.jsonl')
    if hashlib.sha256(payload).hexdigest() != json.loads(record('tracking/import.json'))['baseline_sha256']:
        raise ValueError('Protected baseline digest differs')
    rows = [json.loads(line) for line in payload.splitlines()]
    required = {r['rva']: r['form'] for r in rows if r['state'] in MATCHED}
    # Early migration roots predate the incremental qualification ledger.
    name = 'tracking/qualified.jsonl'
    present = (root/name).is_file() if revision is None else subprocess.run(
        ['git','-C',str(root),'cat-file','-e',revision+':'+name],capture_output=True).returncode == 0
    if present:
        for line in record(name).splitlines():
            row = json.loads(line)
            if row['form'] not in ('c','hybrid','assembly') or row['rva'] in required:
                raise ValueError('Duplicate or invalid incremental qualification')
            required[row['rva']] = row['form']
    if not source_forms:
        return set(required)
    forms = {r: {'form': form} for r, form in required.items()}
    if revision is not None:
        from source_forms import revision_forms, enforce_c_first
        names = git(root,'ls-tree','-r','--name-only',revision,'--','tracking/records/functions').decode().splitlines()
        tracked = [json.loads(line) for name in names for line in record(name).splitlines()]
        actual = revision_forms(root,revision,[f for f in tracked if f['rva'] in required])
        enforce_c_first(forms,actual)
        forms = actual
    return set(required), forms


def enforce(report, required, *, runtime_provided=()):
    results={r['rva']:r['state'] for r in report['functions']}
    regressed={r for r in required if r not in runtime_provided and results.get(r) not in MATCHED}
    if regressed:
        raise ValueError('Previously matched functions regressed or disappeared: '+', '.join(hex(r) for r in sorted(regressed)))


def check_imports(root):
    from windows_imports import validate
    result=validate(root)
    print('PASS: semantic non-code import section and',result['checked_iat_correspondences'],'IAT correspondences')


def check_resources(root, report):
    from matching_core import sha
    from windows_resources import build
    from windows_tracking import load_target
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Resource build requires one complete production manifest')
    directory = inside(root, manifests[0]).parent / 'resources'
    _, original = load_target(root)
    _, artifacts = build(root, original, directory)
    for path in artifacts:
        report['artifacts'][path.relative_to(root).as_posix()] = sha(path.read_bytes())
    print('PASS: ten Windows resources and the complete original resource section')


def check_crt_tables(root, report):
    import crt_tables
    from matching_core import sha
    from windows_tracking import load_target
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('CRT table check requires one complete build manifest')
    name = manifests[0]
    raw = inside(root, name).read_bytes()
    if sha(raw) != report['artifacts'][name]:
        raise ValueError('CRT table build manifest differs from comparison')
    crt_tables.check_prefix(load_target(root)[1], crt_tables.ORIGINAL_TARGETS)
    from vendor_runtime import build_game_initializers
    source_manifest, source_log, obj = build_game_initializers(root)[1]
    proof = source_manifest.with_name('game-initializers.json')
    proof.write_bytes(source_manifest.read_bytes())
    for artifact in (proof, source_log, obj):
        report['artifacts'][artifact.relative_to(root).as_posix()] = sha(artifact.read_bytes())
    print('PASS: eleven original CRT table slots and three function references')


def check_file_sound_storage(root, report):
    source = root / 'decomp/metadata/file_sound_storage.c'
    checker = root / 'tools/file_sound_storage.py'
    if not source.exists() and not checker.exists():
        return
    if not source.is_file() or not checker.is_file():
        raise ValueError('Missing file and sound storage producer or checker')
    import file_sound_storage
    from matching_core import sha
    from windows_tracking import load_target
    if any(not (root / name).is_file() for name in file_sound_storage.INPUTS):
        raise ValueError('Missing file and sound storage input')
    obj, artifacts = file_sound_storage.build(root, load_target(root)[1])
    manifest, source_log, _ = artifacts
    proof = manifest.with_name('file-sound-storage.json')
    proof.write_bytes(manifest.read_bytes())
    for artifact in (proof, source_log, obj):
        report['artifacts'][artifact.relative_to(root).as_posix()] = sha(artifact.read_bytes())
    print('PASS: source-built file/sound/CD storage, 200 initialized bytes')


def check_code_pointer_tables(root, report):
    import lisa_command_tables
    from matching_core import sha
    from windows_tracking import load_target
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Code pointer tables require one complete production manifest')
    raw = inside(root, manifests[0]).read_bytes()
    if sha(raw) != report['artifacts'][manifests[0]]:
        raise ValueError('Memory move build manifest differs from comparison')
    objects = json.loads(raw)['objects']
    for layout in (lisa_command_tables,):
        item = objects[layout.BODY]
        obj = inside(root, item['object'])
        if sha(obj.read_bytes()) != item['sha256']:
            raise ValueError('Code pointer table owner differs from comparison: ' + layout.BODY)
        lisa_command_tables.bind_packet_loop(obj.read_bytes())
        _, artifacts = layout.compile_tables(root, load_target(root)[1], obj)
        for path in artifacts:
            report['artifacts'][path.relative_to(root).as_posix()] = sha(path.read_bytes())
    print('PASS: writable raster command and initializer tables')


def check_lisa_line_tables(root, report):
    from lisa_line_tables import build
    from matching_core import sha
    for path in build(root):
        report['artifacts'][path.relative_to(root).as_posix()] = sha(path.read_bytes())
    print('PASS: twelve writable LISA line tables and 12048 original code-pointer relocations')


def check_stack(root, report):
    from matching_core import sha
    from windows_stack import build
    from windows_tracking import load_target
    _, original = load_target(root)
    _, artifacts = build(root, original)
    for path in artifacts:
        report['artifacts'][path.relative_to(root).as_posix()] = sha(path.read_bytes())
    print('PASS: complete 512-byte writable STACK contribution')


def check_zero_fill(root, report):
    from windows_zero_fill import RECIPE, SOURCE, HEADER, build, validate_bundle
    if not any((root / name).exists() for name in (RECIPE, SOURCE, HEADER)):
        return
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Shared zero-region check requires one complete code build')
    production = inside(root, manifests[0])
    path = build(production, root)
    bundle = validate_bundle(path, production, root)
    for name in [path.relative_to(root).as_posix(), bundle['object'],
                 bundle['source_manifest'], bundle['source_object'], bundle['source_log']]:
        report['artifacts'][name] = sha(inside(root, name).read_bytes())
    report['zero_fill'] = dict(manifest=path.relative_to(root).as_posix(),
                               **bundle['validation'], **bundle['consumers'])
    print('PASS: source-proven shared data layout,',bundle['validation']['data_labels'],
          'labels and',bundle['validation']['logical_region_bytes'],'zero bytes')


def check_renderer_state(root, report):
    from renderer_state import PROOF_FILES, RECIPE, SOURCE, build, regions_in, validate_bundle
    if not any((root / name).exists() for name in (RECIPE, SOURCE)):
        return
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Renderer-state check requires one complete code build')
    production = inside(root, manifests[0])
    path = build(production, root)
    bundle = validate_bundle(path, production, root)
    report['artifacts'][path.relative_to(root).as_posix()] = sha(path.read_bytes())
    for definition, region in regions_in(bundle):
        name = Path(definition.source).stem
        for key in PROOF_FILES:
            artifact = region[key]
            report['artifacts'][artifact] = sha(inside(root, artifact).read_bytes())
        report[name] = dict(manifest=path.relative_to(root).as_posix(),
                            **region['validation'], **region['consumers'])
        print('PASS:', name, region['validation']['initialized_bytes'],
              'initialized bytes and', region['validation']['data_labels'], 'typed labels')
    from matching_core import Coff
    from renderer_state import RENDERER, verify_span_bridge_frames
    from windows_tracking import load_target
    from verify_matching import address_correspondences
    manifest = json.loads(production.read_text())
    owner = manifest['objects'][RENDERER.owner]
    obj = inside(root, owner['object'])
    if owner['exit_code'] or sha(obj.read_bytes()) != owner['sha256']:
        raise ValueError('Renderer span bridge source object differs')
    target, original = load_target(root)
    config = json.loads((root/'decomp/matching.json').read_text())
    addresses = address_correspondences(root, target, inventory(root), config['global_symbols'])
    report['renderer_span_bridge_frames'] = verify_span_bridge_frames(Coff(obj.read_bytes()), original, addresses, root)
    print('PASS: six complete renderer span bridges and naturally emitted native frames')


def check_menu_raster_state(root, report):
    if not (root/'tools/menu_raster_state.py').is_file():
        source = root/'decomp/src/menu.c'
        if source.is_file() and '.data$RZ' in source.read_text():
            raise ValueError('Direct menu raster storage requires its guard')
        return
    from menu_raster_state import authenticate, validate_manifest
    from windows_tracking import load_target
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Menu raster state requires one complete code build')
    report['menu_raster_state'] = dict(native=authenticate(root, load_target(root)[1]),
        compiled=validate_manifest(root, inside(root, manifests[0])))
    print('PASS: direct C menu raster state, 284 initialized bytes and eight real globals')


def check_scene_storage(root, report):
    from scene_flare_storage import HEADER, validate
    if not (root / HEADER).is_file():
        return
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Scene storage check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Scene storage manifest differs from comparison')
    report['scene_storage'] = validate(root, manifest_path=path)
    print('PASS: source-built writable scene span,',
          report['scene_storage']['initialized_bytes'], 'initialized bytes and four canonical fields')


def check_ghost_scores(root, report):
    from ghost_scores_storage import HEADER, validate
    if not (root / HEADER).is_file():
        return
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Style/score storage requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Style/score manifest differs from comparison')
    report['ghost_scores'] = validate(root, manifest_path=path)
    print('PASS: source-built style/score overlap,', report['ghost_scores']['initialized_bytes'],
          'initialized bytes and', report['ghost_scores']['native_references'], 'native references')


def check_font_state(root, report):
    if not (root / 'tools/font_state_storage.py').is_file():
        config = root / 'decomp/matching.json'
        symbols = json.loads(config.read_text()).get('global_symbols', {}) if config.is_file() else {}
        if {'_g_fontSystemData', '_g_fontVersion', '_g_fontSystemInitialized', '_g_fontStrings'}.intersection(symbols):
            raise ValueError('Adopted font state recipe is missing from snapshot')
        return
    from font_state_storage import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Font state requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Font state manifest differs from comparison')
    report['font_state'] = validate(root, manifest_path=path)
    print('PASS: source-built writable font state,', report['font_state']['initialized_bytes'],
          'initialized bytes and', report['font_state']['native_references'], 'native references')


def check_spatial_numeric(root, report):
    if not (root / 'tools/spatial_sound_storage.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and any(name.startswith('?kSpatial') for name in
                                   json.loads(config.read_text()).get('global_symbols', {})):
            raise ValueError('Adopted spatial numeric recipe is missing from snapshot')
        return
    from spatial_sound_storage import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Spatial numeric check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Spatial numeric manifest differs from comparison')
    report['spatial_numeric'] = validate(root, manifest_path=path)
    print('PASS: readonly spatial numeric span, 32 initialized bytes and 13 native references')


def check_input_guids(root, report):
    if not (root / 'tools/input_guid_storage.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and '_g_nativeCLSID_DirectInput' in json.loads(config.read_text()).get('global_symbols', {}):
            raise ValueError('Adopted input GUID recipe is missing from snapshot')
        return
    from input_guid_storage import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Input GUID check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Input GUID manifest differs from comparison')
    report['input_guids'] = validate(root, manifest_path=path)
    print('PASS: readonly input GUID span, 17 complete records and 272 initialized bytes')


def check_game_state_numeric(root, report):
    if not (root / 'tools/game_state_numeric.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and '_g_stateDispatcherNumeric' in json.loads(config.read_text()).get('global_symbols', {}):
            raise ValueError('Adopted dispatcher numeric recipe is missing from snapshot')
        return
    from game_state_numeric import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Dispatcher numeric check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Dispatcher numeric manifest differs from comparison')
    report['game_state_numeric'] = validate(root, manifest_path=path)
    print('PASS: readonly dispatcher numeric span, 48 initialized bytes and 6 native references')


def check_race_resolution_numeric(root, report):
    if not (root / 'tools/race_resolution_numeric.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and '?kResolutionRainFactors@?1??Race_ConfigureScreenResolution@@9@9' in json.loads(config.read_text()).get('global_symbols', {}):
            raise ValueError('Adopted resolution numeric recipe is missing from snapshot')
        return
    from race_resolution_numeric import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Resolution numeric check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Resolution numeric manifest differs from comparison')
    report['race_resolution_numeric'] = validate(root, manifest_path=path)
    print('PASS: readonly resolution numeric span, 16 initialized bytes, 6 ordered numeric reads and 3 independent mode paths')


def check_menu_rotation_numeric(root, report):
    if not (root / 'tools/menu_rotation_numeric.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and '_g_menuFrameRotationFactors' in json.loads(config.read_text()).get('global_symbols', {}):
            raise ValueError('Adopted menu rotation numeric recipe is missing from snapshot')
        return
    from menu_rotation_numeric import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Menu rotation check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Menu rotation manifest differs from comparison')
    report['menu_rotation_numeric'] = validate(root, manifest_path=path)
    print('PASS: readonly menu rotation cells, 24 initialized bytes and 9 unspilled multiply pairs; frame remains different')


def check_menu_text_storage(root, report):
    if not (root / 'tools/menu_text_storage.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and '_g_menuCaptionEditorText' in json.loads(config.read_text()).get('global_symbols', {}):
            raise ValueError('Adopted menu text recipe is missing from snapshot')
        return
    from menu_text_storage import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Menu text check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Menu text manifest differs from comparison')
    report['menu_text_storage'] = validate(root, manifest_path=path)
    print('PASS: writable menu caption/editor span, 32 initialized bytes and 3 field references')


def check_startup_text_storage(root, report):
    if not (root / 'tools/startup_text_storage.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and '_g_gameStartupText' in json.loads(config.read_text()).get('global_symbols', {}):
            raise ValueError('Adopted startup text recipe is missing from snapshot')
        return
    from startup_text_storage import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Startup text check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Startup text manifest differs from comparison')
    report['startup_text_storage'] = validate(root, manifest_path=path)
    print('PASS: writable startup/font text span, 444 initialized bytes and 18 field references')


def check_menu_debug_numeric(root, report):
    if not (root / 'tools/menu_debug_numeric.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and '_g_menuDebugNumeric' in json.loads(config.read_text()).get('global_symbols', {}):
            raise ValueError('Adopted debug numeric recipe is missing from snapshot')
        return
    from menu_debug_numeric import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Debug numeric check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Debug numeric manifest differs from comparison')
    report['menu_debug_numeric'] = validate(root, manifest_path=path)
    print('PASS: source-built readonly debug numeric span,', report['menu_debug_numeric']['initialized_bytes'],
          'initialized bytes and', report['menu_debug_numeric']['native_references'], 'native references')


def check_lisa_lookup_storage(root, report):
    if not (root / 'tools/lisa_lookup_storage.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and '_g_lisaLookupPaths' in json.loads(config.read_text()).get('global_symbols', {}):
            raise ValueError('Adopted LISA lookup path recipe is missing from snapshot')
        return
    from lisa_lookup_storage import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('LISA lookup path check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('LISA lookup path manifest differs from comparison')
    report['lisa_lookup_storage'] = validate(root, manifest_path=path)
    print('PASS: source-built writable LISA lookup path span,', report['lisa_lookup_storage']['initialized_bytes'],
          'initialized bytes and', report['lisa_lookup_storage']['native_references'], 'native references')


def check_menu_scene_paths(root, report):
    if not (root / 'tools/menu_scene_paths.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and '_g_menuSceneResourcePaths' in json.loads(config.read_text()).get('global_symbols', {}):
            raise ValueError('Adopted Scene path recipe is missing from snapshot')
        return
    from menu_scene_paths import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Scene path check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Scene path manifest differs from comparison')
    report['menu_scene_paths'] = validate(root, manifest_path=path)
    print('PASS: source-built writable Scene path span,', report['menu_scene_paths']['initialized_bytes'],
          'initialized bytes and', report['menu_scene_paths']['native_references'], 'native references')


def check_lisa_camera_numeric(root, report):
    if not (root / 'tools/lisa_camera_numeric.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and {'_s_lisaCameraViewportFactors$S2531','_g_lisaProjectionNumeric'} & set(json.loads(config.read_text()).get('global_symbols', {})):
            raise ValueError('Adopted camera numeric recipe is missing from snapshot')
        return
    from lisa_camera_numeric import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Camera numeric check requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Camera numeric manifest differs from comparison')
    report['lisa_camera_numeric'] = validate(root, manifest_path=path)
    print('PASS: source-built readonly camera numeric definitions,', report['lisa_camera_numeric']['initialized_bytes'],
          'initialized bytes and', report['lisa_camera_numeric']['native_references'], 'native references')


def check_surface_state(root, report):
    if not (root / 'tools/surface_state_storage.py').is_file():
        config = root / 'decomp/matching.json'
        if config.is_file() and '_g_nativeSurfaceState' in json.loads(config.read_text()).get('global_symbols', {}):
            raise ValueError('Adopted surface state recipe is missing from snapshot')
        return
    from surface_state_storage import validate
    from matching_core import sha
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Surface state requires one complete build manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Surface state manifest differs from comparison')
    report['surface_state'] = validate(root, manifest_path=path)
    print('PASS: source-built writable surface state,', report['surface_state']['initialized_bytes'],
          'initialized bytes and', report['surface_state']['native_references'], 'native references')


def check_code_order(root, report):
    if not any((root/name).exists() for name in ('decomp/code_order.json','tools/code_order.py')):
        return
    from code_order import active, authenticate, validate
    if not active(root):
        return
    recipe = authenticate(root)
    manifests=[name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests)!=1:
        raise ValueError('Code order requires one complete production manifest')
    path=inside(root,manifests[0])
    if any(v['sha256'] is None for v in json.loads(path.read_text())['objects'].values()):
        report['code_order']={'state':'blocked','reason':'Complete source compilation is required for linker order'}
        print('BLOCKED: code order requires every complete compiled owner')
        return
    report['code_order']=validate(root,manifest_path=path)
    print('PASS: authenticated linker order covers',report['code_order']['functions'],'complete source functions')
    from raster_padding import build
    from matching_core import sha
    from windows_tracking import load_target
    _, original = load_target(root)
    _, payloads, artifacts = build(root, original, recipe)
    for artifact in artifacts:
        report['artifacts'][artifact.relative_to(root).as_posix()] = sha(artifact.read_bytes())
    report['raster_padding'] = dict(gaps=len(payloads), padding_bytes=sum(len(data) for _, data in payloads))
    print('PASS: source-generated raster padding covers', len(payloads), 'authenticated gaps')


def check_text_coverage(root, report):
    from code_coverage import validate as coverage
    from matching_core import sha
    from matching_build import write_json
    manifests = [name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests) != 1:
        raise ValueError('Text coverage requires one complete production manifest')
    path = inside(root, manifests[0])
    if sha(path.read_bytes()) != report['artifacts'][manifests[0]]:
        raise ValueError('Text coverage manifest differs from comparison')
    renderer_bundle = None
    if (root / 'tools/renderer_fragments.py').exists():
        import renderer_fragments
        renderer_bundle = renderer_fragments.build(root)
        bundle = renderer_fragments.validate_bundle(renderer_bundle, root)
        for name, digest in bundle['artifacts'].items():
            report['artifacts'][name] = digest
        report['artifacts'][renderer_bundle.relative_to(root).as_posix()] = sha(renderer_bundle.read_bytes())
    result = coverage(root, renderer_bundle=renderer_bundle)
    proof = path.parent / 'text-coverage.json'
    write_json(proof, result)
    report['artifacts'][proof.relative_to(root).as_posix()] = sha(proof.read_bytes())
    result.pop('gap_evidence')
    report['text_coverage'] = result
    print('PASS: complete original .text coverage classified;',
          result['byte_categories']['unproduced_renderer_fragment'],
          'renderer fragment bytes remain unproduced; CRT alignment has whole producers')


def check_cdp_dispatch(root, report):
    if not (root/'tools/cdp_dispatch.py').exists():
        return
    from cdp_dispatch import build, validate_bundle
    from matching_core import sha
    manifests=[name for name in report['artifacts'] if name.endswith('/build.json')]
    if len(manifests)!=1:
        raise ValueError('CDP control span requires one complete production manifest')
    production = inside(root,manifests[0])
    path = build(production,root)
    bundle = validate_bundle(path,production,root)
    for name in [path.relative_to(root).as_posix(), bundle['object'], bundle['source_manifest'],
                 bundle['source_object'], bundle['source_log']]:
        report['artifacts'][name] = sha(inside(root,name).read_bytes())
    report['cdp_dispatch']=dict(manifest=path.relative_to(root).as_posix(), **bundle['validation'])
    print('PASS: source-built CDP dispatch/state, 1028 bytes and 256 code-pointer relocations')


def check_production_report(root, report):
    check_spatial_numeric(root, report)
    check_input_guids(root, report)
    check_game_state_numeric(root, report)
    check_race_resolution_numeric(root, report)
    check_menu_rotation_numeric(root, report)
    check_menu_text_storage(root, report)
    check_startup_text_storage(root, report)
    check_scene_storage(root, report)
    check_ghost_scores(root, report)
    check_font_state(root, report)
    check_menu_debug_numeric(root, report)
    check_lisa_lookup_storage(root, report)
    check_menu_scene_paths(root, report)
    check_lisa_camera_numeric(root, report)
    check_surface_state(root, report)
    check_zero_fill(root, report)
    check_renderer_state(root, report)
    check_menu_raster_state(root, report)
    check_code_order(root, report)
    check_text_coverage(root, report)
    check_cdp_dispatch(root, report)
    check_crt_tables(root, report)
    check_file_sound_storage(root, report)
    check_resources(root, report)
    check_code_pointer_tables(root, report)
    check_stack(root, report)
    check_lisa_line_tables(root, report)


def complete(root=ROOT, rvas=None):
    # Conservative full comparison protects header/global/compiler consumers.
    from module_ownership import validate
    from source_audit import definitions
    validate(root,inventory(root),lambda text:{d['symbol']:d for d in definitions(text)})
    check_imports(root)
    report=run(root,record=False)
    required, previous_forms = protected(root, source_forms=True)
    enforce(report,required,runtime_provided={f['rva'] for f in inventory(root) if supplied_by_runtime(f)})
    from source_forms import enforce_c_first, implementation_forms
    enforce_c_first(previous_forms, implementation_forms(root, inventory(root)))
    check_production_report(root, report)
    if rvas and set(rvas)-{r['rva'] for r in report['functions']}:
        raise ValueError('Requested functions require reconstructed source before completion')
    from windows_tracking import record_matching
    record_matching(report,root)
    data=export(root)
    export(root,check=True)
    print('Progress recorded; unmatched/blocked functions remain incomplete. Snapshot:',data['snapshot_id'])
    return data


def staged_check(root=ROOT):
    names=git(root,'diff','--cached','--name-only','-z','--no-renames').decode().split('\0')
    if any(n.startswith('Ignition/') for n in names if n):
        raise ValueError('Original binaries/assets must not change')
    previous_common = subprocess.run(
        ['git', '-C', str(root), 'cat-file', '-e', 'HEAD:tools/vendor_common_layout.py'],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    if previous_common:
        required_common = {'tools/vendor_common_layout.py', 'tools/vendor_runtime.py',
                           'decomp/zero_fill.json', 'tools/windows_zero_fill.py',
                           'decomp/metadata/windows_zero_fill.c', 'decomp/include/windows_zero_fill.h'}
        if not required_common <= set(git(root, 'ls-files', '-z').decode().split('\0')):
            raise ValueError('Adopted runtime common layout is missing from index')
        if json.loads(git(root, 'show', ':decomp/zero_fill.json'))['schema_version'] != 2:
            raise ValueError('Adopted runtime common ownership cannot downgrade its recipe')
    previous_private = subprocess.run(
        ['git', '-C', str(root), 'cat-file', '-e', 'HEAD:tools/vendor_private_bss.py'],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    if previous_private and not {'tools/vendor_private_bss.py', 'tools/vendor_runtime.py'} <= set(
            git(root, 'ls-files', '-z').decode().split('\0')):
        raise ValueError('Adopted private runtime BSS audit is missing from index')
    previous_file_sound = subprocess.run(
        ['git', '-C', str(root), 'cat-file', '-e', 'HEAD:decomp/metadata/file_sound_storage.c'],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    if previous_file_sound and not {
            'decomp/metadata/file_sound_storage.c', 'tools/file_sound_storage.py',
            'tools/file_mode_storage.py', 'tools/cd_command_storage.py',
            'decomp/src/file.c', 'decomp/src/audio.c'} <= set(
                git(root, 'ls-files', '-z').decode().split('\0')):
        raise ValueError('Adopted file and sound storage is missing from index')
    previous_order = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:decomp/code_order.json'],
                                    stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_order and not {'decomp/code_order.json','tools/code_order.py'} <= set(git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted source-code order is missing from index')
    previous_initializer_debug = subprocess.run(
        ['git', '-C', str(root), 'cat-file', '-e', 'HEAD:decomp/lisa_initializer_debug.json'],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    if previous_initializer_debug and not {
            'decomp/lisa_initializer_debug.json', 'tools/lisa_initializer_debug.py',
            'docs/ghidra/windows_lisa_initializer_debug_absence.md'} <= set(
                git(root, 'ls-files', '-z').decode().split('\0')):
        raise ValueError('Adopted native initializer debug evidence is missing from index')
    previous_native_absence = subprocess.run(
        ['git', '-C', str(root), 'cat-file', '-e', 'HEAD:decomp/native_fpo_absence.json'],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    if previous_native_absence and not {
            'decomp/native_fpo_absence.json', 'tools/native_fpo_absence.py',
            'docs/ghidra/windows_native_fpo_absence.md'} <= set(
                git(root, 'ls-files', '-z').decode().split('\0')):
        raise ValueError('Adopted native FPO absence evidence is missing from index')
    previous_graphics_fpo = subprocess.run(
        ['git', '-C', str(root), 'cat-file', '-e', 'HEAD:decomp/graphics_fpo_parameters.json'],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    if previous_graphics_fpo and not {
            'decomp/graphics_fpo_parameters.json', 'tools/graphics_fpo_parameters.py',
            'docs/ghidra/windows_graphics_fpo_parameters.md'} <= set(
                git(root, 'ls-files', '-z').decode().split('\0')):
        raise ValueError('Adopted graphics FPO parameter evidence is missing from index')
    previous_text_coverage = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/code_coverage.py'],
                                          stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    library_coverage = {'tools/code_coverage.py', 'tools/runtime_providers.py',
                        'decomp/runtime_providers.json', 'decomp/metadata/windows_runtime_abi.c',
                        'decomp/metadata/windows_runtime_layouts.h'}
    if previous_text_coverage and not library_coverage <= set(
            git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted source/library coverage evidence is missing from index')
    previous_renderer_fragments = subprocess.run(
        ['git', '-C', str(root), 'cat-file', '-e', 'HEAD:tools/renderer_fragments.py'],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode == 0
    if previous_renderer_fragments:
        from renderer_fragments import INPUTS
        if not INPUTS <= set(git(root, 'ls-files', '-z').decode().split('\0')):
            raise ValueError('Adopted renderer assembly source/toolchain/evidence is missing from index')
    previous_spatial = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/spatial_sound_storage.py'],
                                     stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_spatial and not {'tools/spatial_sound_storage.py','decomp/src/race.c'} <= set(
            git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted spatial numeric component is missing from index')
    previous_guids = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/input_guid_storage.py'],
                                   stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_guids and not {'tools/input_guid_storage.py','decomp/src/input.c',
                               'docs/ghidra/windows_input_guid_storage.md'} <= set(
            git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted input GUID component is missing from index')
    previous_dispatcher = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/game_state_numeric.py'],
                                        stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_dispatcher and not {'tools/game_state_numeric.py','decomp/src/game_state.c'} <= set(
            git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted dispatcher numeric component is missing from index')
    previous_resolution = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/race_resolution_numeric.py'],
                                        stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_resolution and not {'tools/race_resolution_numeric.py','decomp/src/race.c'} <= set(
            git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted resolution numeric component is missing from index')
    previous_rotation = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/menu_rotation_numeric.py'],
                                      stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_rotation and not {'tools/menu_rotation_numeric.py','decomp/src/menu.c'} <= set(
            git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted menu rotation numeric component is missing from index')
    previous_menu_text = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/menu_text_storage.py'],
                                       stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_menu_text and not {'tools/menu_text_storage.py','decomp/src/menu.c'} <= set(
            git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted menu text component is missing from index')
    previous_startup_text = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/startup_text_storage.py'],
                                         stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_startup_text and not {'tools/startup_text_storage.py','decomp/include/startup_text.h',
                                      'decomp/src/resources.c','decomp/src/platform.c'} <= set(
            git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted startup text component is missing from index')
    # An adopted backing recipe cannot disappear while leaving external views.
    previous_zero = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:decomp/zero_fill.json'],
                                   stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_zero:
        required_zero = {'decomp/zero_fill.json','decomp/metadata/windows_zero_fill.c',
                         'decomp/include/windows_zero_fill.h','tools/windows_zero_fill.py'}
        index_names = set(git(root,'ls-files','-z').decode().split('\0'))
        if not required_zero <= index_names:
            raise ValueError('Adopted shared backing component is missing from index')
    previous_renderer = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:decomp/renderer_state.json'],
                                       stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_renderer:
        required_renderer = {'decomp/renderer_state.json','decomp/metadata/renderer_state.c',
                             'tools/renderer_state.py','decomp/include/renderer.h'}
        for name in ('lisa_raster_state', 'lisa_shaded_state', 'lisa_line_state',
                     'lisa_quad_state', 'lisa_context_state', 'lisa_perspective_state', 'lisa_flat_tail_state',
                     'renderer_sprite_scratch', 'input_gear_state',
                     'input_axis_state', 'input_timer_state'):
            previous = subprocess.run(['git', '-C', str(root), 'cat-file', '-e',
                                       'HEAD:decomp/'+name+'.json'],
                                      stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            if previous.returncode == 0:
                required_renderer.update({'decomp/'+name+'.json', 'decomp/metadata/'+name+'.c'})
        if not required_renderer <= set(git(root,'ls-files','-z').decode().split('\0')):
            raise ValueError('Adopted renderer backing component is missing from index')
    previous_scene = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/scene_flare_storage.py'],
                                    stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_scene:
        required_scene = {'tools/scene_flare_storage.py','decomp/include/race_scene_init.h'}
        if not required_scene <= set(git(root,'ls-files','-z').decode().split('\0')):
            raise ValueError('Adopted scene storage component is missing from index')
    previous_menu_raster = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/menu_raster_state.py'],
        stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_menu_raster and not {'tools/menu_raster_state.py','decomp/src/menu.c'} <= set(
            git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted direct menu raster component is missing from index')
    previous_scores = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:decomp/include/race_ghost_scores.h'],
                                    stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_scores:
        required_scores = {'decomp/include/race_ghost_scores.h','decomp/src/race_ghost_save.c',
                           'tools/ghost_scores_storage.py'}
        if not required_scores <= set(git(root,'ls-files','-z').decode().split('\0')):
            raise ValueError('Adopted style/score backing component is missing from index')
    previous_font = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/font_state_storage.py'],
                                   stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_font:
        required_font = {'tools/font_state_storage.py','decomp/src/font.c','decomp/include/geputget.h'}
        if not required_font <= set(git(root,'ls-files','-z').decode().split('\0')):
            raise ValueError('Adopted font storage component is missing from index')
    previous_debug = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/menu_debug_numeric.py'],
                                    stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_debug:
        required_debug = {'tools/menu_debug_numeric.py','decomp/src/menu.c'}
        if not required_debug <= set(git(root,'ls-files','-z').decode().split('\0')):
            raise ValueError('Adopted debug numeric component is missing from index')
    previous_scene_paths = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/menu_scene_paths.py'],
                                          stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_scene_paths:
        required_scene_paths = {'tools/menu_scene_paths.py','decomp/src/menu.c','decomp/include/menu_scene_paths.h'}
        if not required_scene_paths <= set(git(root,'ls-files','-z').decode().split('\0')):
            raise ValueError('Adopted scene path component is missing from index')
    previous_lookup = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/lisa_lookup_storage.py'],
                                     stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_lookup:
        required_lookup = {'tools/lisa_lookup_storage.py','decomp/src/lisa3d.c',
                           'decomp/src/file.c','decomp/src/log.c','decomp/include/lisa_lookup_paths.h'}
        if not required_lookup <= set(git(root,'ls-files','-z').decode().split('\0')):
            raise ValueError('Adopted LISA lookup path component is missing from index')
    previous_camera = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/lisa_camera_numeric.py'],
                                     stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_camera:
        required_camera = {'tools/lisa_camera_numeric.py','decomp/src/lisa3d.c'}
        if not required_camera <= set(git(root,'ls-files','-z').decode().split('\0')):
            raise ValueError('Adopted camera numeric component is missing from index')
    previous_surface = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/surface_state_storage.py'],
                                      stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_surface:
        required_surface = {'tools/surface_state_storage.py','decomp/src/surface.c'}
        if not required_surface <= set(git(root,'ls-files','-z').decode().split('\0')):
            raise ValueError('Adopted surface storage component is missing from index')
    previous_cdp = subprocess.run(['git','-C',str(root),'cat-file','-e','HEAD:tools/cdp_dispatch.py'],
                                  stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode == 0
    if previous_cdp and not {'tools/cdp_dispatch.py','decomp/metadata/cdp_dispatch.c'} <= set(git(root,'ls-files','-z').decode().split('\0')):
        raise ValueError('Adopted CDP control-span check is missing from index')
    from port_private import staged
    staged(root)


def validate_snapshot(root, baseline):
    from module_ownership import validate
    from source_audit import definitions
    validate(root,inventory(root),lambda text:{d['symbol']:d for d in definitions(text)})
    check_imports(root)
    data=audit(root)
    export(root,check=True)
    required, previous_forms=protected(baseline, source_forms=True)
    from source_forms import enforce_c_first, implementation_forms
    enforce_c_first(previous_forms, implementation_forms(root, inventory(root)))
    claims={f['rva'] for f in data['functions'] if f['matching']['state'] in MATCHED}
    report=run(root)
    enforce(report,required|claims,runtime_provided={f['rva'] for f in inventory(root) if supplied_by_runtime(f)})
    check_production_report(root, report)
    # Every reconstructed function needs a current, honest result before commit.
    latest={f['rva']:f['matching']['state'] for f in data['functions']}
    for result in report['functions']:
        if latest[result['rva']] != result['state']:
            raise ValueError('Staged progress differs from fresh comparison; run workflow complete')


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    sub=parser.add_subparsers(dest='command',required=True)
    targets=sub.add_parser('targets',help='List unfinished recovery from smallest original function to largest')
    targets.add_argument('--nonmatching-only',action='store_true',help='Diagnostic subset excluding current relocation matches')
    targets.add_argument('--limit',type=int,help='Maximum ranked targets; zero shows all. Default: all for differing-target JSON, otherwise 20')
    targets.add_argument('--blocker-plan', action='append', default=[], type=Path,
                         help='Also read a retained experiment plan with a custom output path (repeatable)')
    targets.add_argument('--json',action='store_true',help='Print machine-readable results')
    pre=sub.add_parser('preflight')
    pre.add_argument('--rva',action='append',type=lambda s:int(s,0),default=[])
    pre.add_argument('--file',action='append',default=[])
    pre.add_argument('--module',action='append',default=[])
    pre.add_argument('--placement-reason',default='')
    plan=sub.add_parser('experiment-plan',help='Freeze an evidence-backed prediction before changing source')
    plan.add_argument('--all-targets', action='store_true', help='Record the full high-level backlog after the differing-function milestone')
    plan.add_argument('--blocker-plan', action='append', default=[], type=Path, help='Also read this retained blocker plan (repeatable)')
    plan.add_argument('--spec',type=Path,required=True)
    plan.add_argument('--parent-control',type=Path,help='Unchanged frozen parent rebuilt with current background inputs')
    plan.add_argument('--baseline',type=Path,required=True)
    plan.add_argument('--source-ref',required=True)
    plan.add_argument('--output',type=Path,required=True)
    continuation=sub.add_parser('experiment-continue',help='Select a verified partial review as the default parent for its RVA')
    continuation.add_argument('--review',type=Path,required=True)
    trial=sub.add_parser('experiment-build',help='Build complete planned owners and diagnose regressions without recording matches')
    trial.add_argument('--plan',type=Path,required=True)
    trial.add_argument('--source-ref',required=True)
    trial.add_argument('--output',type=Path,required=True)
    summary=sub.add_parser('experiment-summary',help='Summarize shared owner blockers from retained experiment reviews')
    summary.add_argument('--review',type=Path,action='append',required=True)
    summary.add_argument('--output',type=Path,required=True)
    done=sub.add_parser('complete')
    done.add_argument('--rva',action='append',type=lambda s:int(s,0))
    check=sub.add_parser('check')
    check.add_argument('--staged',action='store_true')
    validate=sub.add_parser('validate-snapshot',help=argparse.SUPPRESS)
    validate.add_argument('--baseline',type=Path,required=True)
    sub.add_parser('install-hooks')
    msg=sub.add_parser('commit-message'); msg.add_argument('path',type=Path)
    args=parser.parse_args()
    try:
        if args.command=='targets':
            show_targets(nonmatching_only=args.nonmatching_only, limit=args.limit, as_json=args.json,
                         blocker_plans=args.blocker_plan)
        elif args.command=='experiment-plan':
            from experiment_review import prepare
            prepare(ROOT,args.spec,args.baseline,args.source_ref,args.output,
                    nonmatching_only=not args.all_targets, blocker_plans=args.blocker_plan, parent_control=args.parent_control)
            print('Prediction frozen:',args.output,'; no acceptance or scheduling change')
        elif args.command=='experiment-continue':
            from integration_handoff import select_continuation
            print(json.dumps(select_continuation(ROOT,args.review),indent=2))
        elif args.command=='experiment-build':
            from experiment_review import execute
            result=execute(ROOT,args.plan,args.source_ref,args.output)
            print('Experiment review:',args.output)
            print('Prediction:',json.dumps(result['prediction']))
            if result['parent_comparison']:
                print('Parent candidate:',result['parent_comparison']['snapshot']['ref'])
            regression = result['production_regression']
            print('Production regressions among', regression['protected_count'], 'protected matches:',
                  ','.join(hex(n) for n in regression['regressed_rvas']) or 'none')
            for conflict in result['numeric_binding_conflicts']:
                users = ', '.join(hex(n) for n in conflict['consumer_rvas']) or 'unmapped'
                print(f"Numeric binding conflict: {conflict['owner']} {conflict['symbol']} at {conflict['mapped_va']:#x}, consumer RVAs {users}")
            print('No accepted progress; independent review and normal qualification gates remain required')
        elif args.command=='experiment-summary':
            from experiment_review import summarize
            result=summarize(ROOT,args.review,args.output)
            print(json.dumps(result,indent=2))
        elif args.command=='preflight':
            audit()
            known={f['rva'] for f in inventory()}
            if set(args.rva)-known:
                raise ValueError('Unknown RVA')
            for name in args.file:
                inside(ROOT,name)
            modules=json.loads((ROOT/'decomp/modules.json').read_text(encoding='utf-8'))['modules']
            if set(args.module)-set(modules):
                raise ValueError('Unknown owner module')
            if args.rva and (not args.module or not args.placement_reason or not args.file):
                raise ValueError('Reconstruction preflight requires modules, source files and placement reason')
            from module_ownership import placement
            placement(ROOT,inventory(),args.rva,args.file,args.module,args.placement_reason)
            print('PASS: target, inventory and declared scope; no matching claim')
        elif args.command=='complete':
            complete(rvas=args.rva)
        elif args.command=='check':
            staged_check()
        elif args.command=='validate-snapshot':
            validate_snapshot(ROOT,args.baseline)
        elif args.command=='install-hooks':
            existing=subprocess.run(['git','-C',str(ROOT),'config','--get','core.hooksPath'],capture_output=True,text=True).stdout.strip()
            if existing and existing!='.githooks':
                raise ValueError('Different hook path already configured')
            subprocess.run(['git','-C',str(ROOT),'config','core.hooksPath','.githooks'],check=True)
        elif args.command=='commit-message':
            text=args.path.read_text(encoding='utf-8')
            if not re.match(r'(feat|fix|re|port|docs|test|refactor|chore)(\([^\n]+\))?: .+',text):
                raise ValueError('Conventional Commit message required')
            names=git(ROOT,'diff','--cached','--name-only').decode().splitlines()
            if any(n.startswith('decomp/src/') for n in names) and not re.search(r'(?m)^RVA: 0x[0-9a-fA-F]+$',text):
                raise ValueError('Source reconstruction commits require RVA trailers')
        return 0
    except (ValueError,OSError,KeyError,sqlite3.Error,subprocess.CalledProcessError) as exc:
        print('[FAIL]',exc,file=sys.stderr)
        return 1

if __name__=='__main__':
    sys.exit(main())
