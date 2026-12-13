"""Bounded C/C++ VC4.2 hypotheses on complete owners; never adopts candidates."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import uuid

import pefile

from matching_build import ROOT, build, input_hashes, toolchain, windows_path, write_json
from matching_core import Coff, compare_function, sha
from source_forms import implementation_forms
from verify_matching import address_correspondences, placed_region
from windows_tracking import inside, inventory, inventory_hash, load_target

RECIPE = 'decomp/compiler_calibration.json'
EXPERIMENTS = (('size', '/O1'), ('global-optimization-off', '/Og-'), ('i386', '/G3'))
FRONTENDS = (('frontend-c', '/TC'), ('frontend-cpp', '/TP'))


def experiment_flags(command, option):
    """Change one control; frontend-only trials retain source and linkage text."""
    flags = command[:-2]
    if option in ('/TC', '/TP'):
        flags = [flag for flag in flags if flag.upper() not in ('/TC', '/TP')]
    return flags + ([option] if option else [])


def frontend(command):
    modes = [flag.upper() for flag in command if flag.upper() in ('/TC', '/TP')]
    if len(modes) != 1:
        raise ValueError('Calibration requires one explicit frontend')
    return {'/TC': 'C', '/TP': 'C++'}[modes[0]]


def corpus(root=ROOT):
    recipe = json.loads((root/RECIPE).read_text())
    target, original = load_target(root)
    if (set(recipe) != {'schema_version', 'target_sha256', 'cases'} or recipe['schema_version'] != 1
            or recipe['target_sha256'] != sha(original) or not 10 <= len(recipe['cases']) <= 25):
        raise ValueError('Calibration requires 10–25 cases bound to the authenticated target')
    functions = {f['rva']: f for f in inventory(root)}
    forms = implementation_forms(root, list(functions.values()))
    image = pefile.PE(data=original, fast_load=True)
    seen = set()
    for case in recipe['cases']:
        if set(case) != {'rva', 'symbol', 'source', 'family', 'byte_size', 'original_sha256', 'evidence'}:
            raise ValueError('Unexpected calibration case fields')
        rva = case['rva']; fn = functions.get(rva)
        if rva in seen or fn is None or not case['family']:
            raise ValueError('Duplicate/unknown calibration case')
        seen.add(rva)
        if (fn['analysis_stage'] != 'reconstructed' or forms[rva]['form'] != 'c'
                or fn['symbol_name'] != case['symbol'] or fn['source_path'] != case['source']
                or fn['code_ranges'] != [dict(rva=rva, byte_size=case['byte_size'])]
                or fn['routine_sha256'] != case['original_sha256']
                or sha(image.get_data(rva, case['byte_size'])) != case['original_sha256']
                or not inside(root, case['evidence']).is_file()):
            raise ValueError('Calibration requires an assembly-free C/C++ case in a complete owner and original fingerprint: '+case['symbol'])
    return recipe['cases'], target, original


def compare_cases(coff, cases, image, symbols):
    rows = []
    for case in cases:
        va = image.OPTIONAL_HEADER.ImageBase + case['rva']
        row = dict(rva=case['rva'], symbol=case['symbol'], source=case['source'], family=case['family'])
        try:
            (code, refs), bound = placed_region(coff, '_'+case['symbol'], va, case['byte_size'], symbols)
            row.update(compare_function(image.get_data(case['rva'], case['byte_size']), code, va, refs, bound))
            row['relocations_sha256'] = sha(json.dumps(refs, sort_keys=True).encode())
        except ValueError as exc:
            row.update(state='blocked', reason=str(exc))
        rows.append(row)
    return rows


def adjacent_externs(source):
    """Change declaration order only, using two existing adjacent object externs."""
    pattern = (r'(?m)^extern (?:volatile )?(?:int32_t|uint32_t|int|unsigned int)'
               r'(?: volatile)?\s+[A-Za-z_]\w*(?:\[\d+\])?;[^\S\n]*(?:/\*[^\n]*?\*/)?[^\S\n]*$')
    matches = list(re.finditer(pattern, source))
    for left, right in zip(matches, matches[1:]):
        between = source[left.end():right.start()]
        if not between.strip():
            changed = source[:left.start()]+right[0]+between+left[0]+source[right.end():]
            return changed, dict(first_line=source.count('\n', 0, left.start())+1,
                                 first_declaration=left[0], second_declaration=right[0])
    return None, dict(reason='No adjacent eligible existing object extern declarations')


def experiment_environment(compiler, root):
    env = os.environ.copy()
    for key in ('CL', '_CL_', 'INCLUDE', 'LIB'):
        env.pop(key, None)
    env.update(INCLUDE=windows_path(compiler/'include'), LIB=windows_path(compiler/'lib'))
    if os.name != 'nt':
        env.update(WINEDEBUG='-all', WINEPREFIX=os.environ.get(
            'IGNITION_MATCH_WINEPREFIX', str(root.parent/'runtime/wine-msvc420')))
    return env


def run(root=ROOT):
    cases, target, original = corpus(root)
    initial = input_hashes(root)
    compiler = toolchain(root)
    image = pefile.PE(data=original, fast_load=True)
    config = json.loads((root/'decomp/matching.json').read_text())
    symbols = address_correspondences(root, target, inventory(root), config['global_symbols'])
    owners = sorted({c['source'] for c in cases})
    directory = root/'build/compiler-calibration'/uuid.uuid4().hex
    directory.mkdir(parents=True)
    inventory_digest = inventory_hash(root)
    report = dict(schema_version=2, inputs=initial, inventory_sha256=inventory_digest, target_sha256=sha(original),
                  toolchain_lock=sha((root/'decomp/toolchain.lock.json').read_bytes()),
                  cases=cases, baseline=[], experiments=[], artifacts={},
                  production_changes=False, historical_profile_qualified=False,
                  exact_executable_equality=False, historical_language_confidence='unknown',
                  language_scope='Frontend experiments do not establish historical source language')
    for tag in ('baseline-a', 'baseline-b'):
        path = build(root, owners)
        manifest = json.loads(path.read_text())
        rows = []
        for source, item in manifest['objects'].items():
            if item['exit_code'] or not item['sha256']:
                raise ValueError('Calibration baseline owner does not compile: '+source)
            obj = inside(root, item['object'])
            if sha(obj.read_bytes()) != item['sha256']:
                raise ValueError('Calibration baseline object hash differs')
            rows += compare_cases(Coff(obj.read_bytes()), [c for c in cases if c['source']==source], image, symbols)
            for name in (item['object'], item['log']):
                report['artifacts'][name] = sha(inside(root, name).read_bytes())
        report['baseline'].append(dict(name=tag, manifest=path.relative_to(root).as_posix(), functions=rows,
                                       owner_frontends={source: frontend(item['command'])
                                                        for source, item in manifest['objects'].items()}))
        report['artifacts'][path.relative_to(root).as_posix()] = sha(path.read_bytes())
        if any(row['state'] != 'relocation_match' for row in rows):
            write_json(directory/'report.json', report)
            raise ValueError('Calibration baseline is unfinished; see '+str(directory/'report.json'))
    signature = lambda rows: {r['rva']: (r['object_code_sha256'], r['relocations_sha256']) for r in rows}
    report['baseline_code_and_relocations_reproducible'] = (
        signature(report['baseline'][0]['functions']) == signature(report['baseline'][1]['functions']))
    if not report['baseline_code_and_relocations_reproducible']:
        raise ValueError('C/C++ calibration baseline is not reproducible')
    env = experiment_environment(compiler, root)
    for source in owners:
        item = manifest['objects'][source]
        original_source = inside(root, source)
        text = original_source.read_text(encoding='utf-8-sig')
        reordered, declaration_proof = adjacent_externs(text)
        variants = [(tag, option, None) for tag, option in FRONTENDS + EXPERIMENTS]
        variants.append(('source-path', None, text))
        if reordered is not None:
            variants.append(('existing-declaration-order', None, reordered))
        else:
            report['experiments'].append(dict(source=source, name='existing-declaration-order',
                                               state='skipped', **declaration_proof))
        for tag, option, overlay in variants:
            work = directory/tag/Path(source).stem
            work.mkdir(parents=True)
            compile_source = original_source
            if overlay is not None:
                compile_source = work/original_source.name
                compile_source.write_text(overlay, encoding='utf-8', newline='\n')
            obj, log = work/original_source.with_suffix('.obj').name, work/'compile.log'
            # Retain all actual production flags and apply one documented control.
            command = experiment_flags(item['command'], option)+[
                '/I'+windows_path(original_source.parent), '/Fo'+windows_path(obj), windows_path(compile_source)]
            completed = subprocess.run(command, cwd=work, env=env, stdout=subprocess.PIPE,
                                       stderr=subprocess.STDOUT, timeout=120)
            log.write_bytes(completed.stdout)
            row = dict(source=source, name=tag, command=command, exit_code=completed.returncode,
                       frontend=frontend(command), historical_language_confidence='unknown',
                       linkage_hypothesis='Unchanged complete-owner source and declarations',
                       compiler_process_boundary='One fresh compiler invocation for the complete owner',
                       source_path=compile_source.relative_to(root).as_posix(),
                       source_sha256=sha(compile_source.read_bytes()), log=log.relative_to(root).as_posix())
            if tag == 'existing-declaration-order':
                row['declaration_change'] = declaration_proof
            if completed.returncode or not obj.is_file():
                row.update(state='blocked', reason='Complete experimental owner does not compile')
            else:
                coff = Coff(obj.read_bytes())
                row.update(state='compared', object=obj.relative_to(root).as_posix(),
                           emitted_function_symbols=sorted(s['name'] for s in coff.symbols.values()
                                                           if s['section'] > 0 and s['type'] & 0x20),
                           functions=compare_cases(coff, [c for c in cases if c['source']==source], image, symbols))
            report['experiments'].append(row)
            for path in (compile_source, obj, log):
                if path.is_file() and path.is_relative_to(directory):
                    report['artifacts'][path.relative_to(root).as_posix()] = sha(path.read_bytes())
            print('EXPERIMENT', tag, source, row['state'], flush=True)
    if input_hashes(root) != initial or inventory_hash(root) != inventory_digest:
        raise ValueError('Production inputs changed during calibration')
    toolchain(root)
    report['scope'] = (f'{len(cases)} assembly-free C/C++ functions from complete production owners. Frontends, flags, source paths and existing '
                       'extern declaration order are diagnostic controls, not adopted settings. No whole-image, '
                       'original translation-unit layout or full toolchain qualification is claimed.')
    write_json(directory/'report.json', report)
    print('Calibration report:', directory/'report.json')
    return directory/'report.json'


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.parse_args()
    run()
