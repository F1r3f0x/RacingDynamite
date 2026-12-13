"""Project only authenticated, fully matched native FPO absences into link copies."""
import json
from pathlib import Path
import struct

import pefile

from matching_build import ROOT
from matching_core import Coff, compare_function, sha
from shared_code_suffix import function_parts
from windows_debug import FPO, require_fpo_absence
from windows_tracking import inside, inventory

RECIPE = 'decomp/native_fpo_absence.json'
TOOL = 'tools/native_fpo_absence.py'
EVIDENCE = 'docs/ghidra/windows_native_fpo_absence.md'
TARGET_SHA256 = '7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
SCOPE_SHA256 = 'bc69e2aa014ec2dfc6684ed98cb18643901b0f755b65787556db5db8c3c5946f'
FPO_FLAGS, LNK_REMOVE = 0x42101048, 0x800
SCOPE_FIELDS = ('source', 'symbol', 'rva', 'byte_size', 'original_sha256')


def active(root=ROOT):
    return any((root / name).exists() for name in (RECIPE, TOOL))


def recipe(root=ROOT):
    if not (root / TOOL).is_file() or not (root / EVIDENCE).is_file():
        raise ValueError('Missing native FPO absence producer or evidence')
    data = json.loads((root / RECIPE).read_text())
    if (set(data) != {'schema_version', 'target_sha256', 'evidence', 'entries'} or
            type(data['schema_version']) is not int or data['schema_version'] != 1 or
            data['target_sha256'] != TARGET_SHA256 or data['evidence'] != EVIDENCE or
            not isinstance(data['entries'], list) or not data['entries']):
        raise ValueError('Unsupported native FPO absence recipe')
    scopes = []
    for row in data['entries']:
        if (not isinstance(row, dict) or set(row) != {*SCOPE_FIELDS, 'compiler_frame'} or
                not isinstance(row['source'], str) or not isinstance(row['symbol'], str) or
                type(row['rva']) is not int or type(row['byte_size']) is not int or
                row['rva'] <= 0 or row['byte_size'] <= 0 or
                not isinstance(row['compiler_frame'], list) or len(row['compiler_frame']) != 5 or
                any(type(v) is not int for v in row['compiler_frame']) or
                row['compiler_frame'][:2] != [0, row['byte_size']] or
                not all(0 <= v <= limit for v, limit in zip(row['compiler_frame'],
                                                          [0xffffffff]*3+[0xffff]*2))):
            raise ValueError('Invalid native FPO absence entry')
        scopes.append({k: row[k] for k in SCOPE_FIELDS})
    digest = sha(json.dumps(scopes, sort_keys=True, separators=(',', ':')).encode())
    if digest != SCOPE_SHA256:
        raise ValueError('Native FPO absence evidence scope changed')
    return data


def _context(original, root):
    if sha(original) != TARGET_SHA256:
        raise ValueError('Native FPO absence requires the authenticated original')
    data = recipe(root)
    order = json.loads((root / 'decomp/code_order.json').read_text())['regions']
    ranges = {(r['source'], r['symbol'], r['rva'], r['byte_size']) for r in order}
    image = pefile.PE(data=original, fast_load=True)
    for row in data['entries']:
        if (row['source'], row['symbol'], row['rva'], row['byte_size']) not in ranges:
            raise ValueError('Native FPO absence lacks an authenticated complete code region')
        body = image.get_data(row['rva'], row['byte_size'])
        if len(body) != row['byte_size'] or sha(body) != row['original_sha256']:
            raise ValueError('Native FPO absence body fingerprint differs')
        require_fpo_absence(original, row['rva'], row['byte_size'])
    from verify_matching import address_correspondences
    target = json.loads((root / 'decomp/target.json').read_text())
    config = json.loads((root / 'decomp/matching.json').read_text())
    functions = inventory(root)
    addresses = address_correspondences(root, target, functions, config['global_symbols'])
    parents = {}
    sources = {r['source'] for r in data['entries']}
    for fn in functions:
        if fn.get('source_path') not in sources or fn['analysis_stage'] != 'reconstructed':
            continue
        parts = function_parts(fn, functions, config)
        for name, span, _ in parts:
            key = (fn['source_path'], name, span['rva'], span['byte_size'])
            parents.setdefault(key, []).append(parts)
    return data['entries'], image, addresses, parents


def _slot(coff, row, removed):
    name = row['symbol']
    definitions = [s for s in coff.symbols.values() if s['name'] == name and
                   s['section'] > 0 and s['type'] & 0x20]
    if len(definitions) != 1:
        raise ValueError('Native FPO absence requires one complete function definition')
    code_section = definitions[0]['section']
    candidates = []
    for i, section in enumerate(coff.sections):
        if coff.take(20 + i*40, 8) != b'.debug$F':
            continue
        if any(any(s['name'] == target and s['section'] == code_section
                   for s in coff.symbols.values()) for _, target, _ in section['relocations']):
            candidates.append((i, section))
    if not candidates:
        return None  # A matching C/C++ implementation may omit its frame naturally.
    if len(candidates) != 1:
        raise ValueError('Duplicate or alias-bound native-absence FPO placeholder')
    index, section = candidates[0]
    if (section['size'] != FPO.size or section['relocations'] != [(0, name, 7)] or
            section['flags'] != FPO_FLAGS | (LNK_REMOVE if removed else 0) or
            section['data'] != FPO.pack(*row['compiler_frame'])):
        raise ValueError('Native-absence FPO placeholder fields, flags or ownership differ')
    return index


def _verify(coff, original, source, removed, context):
    entries, image, addresses, parents = context
    from verify_matching import placed_region
    result = []
    checked = set()
    for row in entries:
        if row['source'] != source:
            continue
        key = (source, row['symbol'], row['rva'], row['byte_size'])
        if key not in parents:
            raise ValueError('Native FPO absence lost its complete parent function')
        for parts in parents[key]:
            for name, span, _ in parts:
                token = (name, span['rva'], span['byte_size'])
                if token in checked:
                    continue
                (body, refs), bound = placed_region(coff, name, 0x400000+span['rva'],
                                                    span['byte_size'], addresses)
                if compare_function(image.get_data(span['rva'], span['byte_size']), body,
                                    0x400000+span['rva'], refs, bound)['state'] != 'relocation_match':
                    raise ValueError('Native FPO absence requires every complete matching parent region')
                checked.add(token)
        index = _slot(coff, row, removed)
        result.append(dict(symbol=row['symbol'], original_rva=row['rva'], bytes=row['byte_size'],
                           compiler_section=index, original_FPO_records=0,
                           method='natural_compiler_absence' if index is None else 'link_copy_section_discard'))
    return result


def verify_objects(manifest, original, root=ROOT):
    context = _context(original, root)
    rows = []
    for source in sorted({r['source'] for r in context[0]}):
        item = manifest['objects'].get(source)
        if not item or item['exit_code']:
            raise ValueError('Missing complete native FPO absence owner')
        raw = inside(root, item['object']).read_bytes()
        if sha(raw) != item['sha256']:
            raise ValueError('Native FPO absence compiler object changed')
        rows.extend(_verify(Coff(raw), original, source, False, context))
    return dict(regions=len(rows), functions=rows, raw_objects_unchanged=True,
                original_records_removed=0, instruction_bytes_changed=0)


def project(raw, original, source, root=ROOT):
    context = _context(original, root)
    coff = Coff(raw)
    rows = _verify(coff, original, source, False, context)
    result = bytearray(raw)
    for row in rows:
        if row['compiler_section'] is not None:
            struct.pack_into('<I', result, 20+40*row['compiler_section']+36, FPO_FLAGS | LNK_REMOVE)
    projected = bytes(result)
    _verify(Coff(projected), original, source, True, context)
    return projected, rows


def verified_discarded_sections(coff, original, source, root=ROOT):
    data = recipe(root)
    names = {r['symbol'] for r in data['entries'] if r['source'] == source}
    relevant = any(s['flags'] & LNK_REMOVE and any(n in names for _, n, _ in s['relocations'])
                   for i, s in enumerate(coff.sections) if coff.take(20+i*40, 8) == b'.debug$F')
    if not relevant:
        return set()
    return {r['compiler_section'] for r in _verify(coff, original, source, True, _context(original, root))
            if r['compiler_section'] is not None}


def verify_linked(original, linked, symbols, root=ROOT):
    entries, original_image, _, _ = _context(original, root)
    image = pefile.PE(data=linked, fast_load=True)
    result = []
    for row in entries:
        entry = symbols.get(row['symbol'])
        owner = Path(row['source']).with_suffix('.obj').name
        if not entry or not entry['function'] or entry['owner'].replace('\\', '/').rsplit('/', 1)[-1] != owner:
            raise ValueError('Linked native FPO absence function owner differs')
        rva = entry['address']-image.OPTIONAL_HEADER.ImageBase
        section = image.get_section_by_rva(rva)
        native = original_image.get_section_by_rva(row['rva'])
        if (section is None or native is None or section.Name != native.Name or
                section.Characteristics != native.Characteristics or
                rva+row['byte_size'] > section.VirtualAddress+min(section.Misc_VirtualSize, section.SizeOfRawData)):
            raise ValueError('Linked native FPO absence complete section/range differs')
        require_fpo_absence(linked, rva, row['byte_size'])
        result.append(dict(symbol=row['symbol'], original_rva=row['rva'], linked_rva=rva,
                           bytes=row['byte_size'], original_FPO_records=0, linked_FPO_records=0))
    return dict(regions=len(result), functions=result, source_reconstruction_credit=0,
                original_absolute_placement_recovered=False, exact_executable_equality=False)
