"""Production source inventory and the C implementations qualified before the cutover."""
import hashlib
import json
from pathlib import Path
import re

from port_records import encode, read_rows
from source_audit import definitions
from source_forms import implementation_forms

# Preserve literals and token boundaries while ignoring whitespace and comments.
TOKENS = re.compile(r"""//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\.\.\.|>>=|<<=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[+*/%&|^=<>!-]=|##|\w+|[^\s]""", re.S)
IDENTIFIER = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')


def load_rename_inverse(root):
    """Return (symbol_inverse, alias_inverse) from tracking/renames.json."""
    path = root/'tracking/renames.json'
    if not path.is_file():
        return {}, {}
    data = json.loads(path.read_bytes())
    out = []
    for key in ('symbols', 'call_aliases'):
        mapping = data.get(key, {})
        if not isinstance(mapping, dict):
            raise ValueError(f'tracking/renames.json {key} must be an object')
        inverse = {}
        for old, new in mapping.items():
            if not (isinstance(old, str) and isinstance(new, str)
                    and IDENTIFIER.fullmatch(old) and IDENTIFIER.fullmatch(new)):
                raise ValueError(f'Invalid rename entry in {key}: {old!r} -> {new!r}')
            if new in inverse:
                raise ValueError(f'Non-bijective rename target in {key}: {new}')
            inverse[new] = old
        out.append(inverse)
    return out[0], out[1]


def definition_tokens(text):
    result = {}
    for entry in definitions(text, include_offsets=True):
        if 'body_span' not in entry:
            continue
        start, end = entry['body_span']
        # Keep original spelling, including literals and operators.
        body = text[start:end]
        result[entry['symbol']] = [t for t in TOKENS.findall(entry['declaration'] + body)
                                   if not t.startswith(('//', '/*'))]
    return result


def definition_digests(text):
    return {sym: hashlib.sha256(encode(tokens).encode()).hexdigest()
            for sym, tokens in definition_tokens(text).items()}


def source_rows(root, functions):
    forms = implementation_forms(root, functions)
    return [dict(rva=f['rva'], symbol=f['symbol_name'], owner=f['source_path'],
                 original_bytes=sum(r['byte_size'] for r in f['code_ranges']),
                 form=forms[f['rva']]['form']) for f in functions]


def inherited_credit(root, rows, *, manifest_path=None, functions=None):
    records = {r['rva']: r for r in read_rows(root/'tracking/inherited_c.jsonl')}
    inverse, alias_inverse = load_rename_inverse(root)
    owners = {}
    credit = set()
    candidates = []
    for row in rows:
        old = records.get(row['rva'])
        if not old or row['form'] != 'c' or Path(row['owner']).suffix != '.c':
            continue
        owner = row['owner']
        if owner not in owners:
            owners[owner] = definition_tokens((root/owner).read_text(encoding='utf-8-sig'))
        tokens = owners[owner].get(row['symbol'])
        if tokens is None:
            candidates.append(row)
            continue
        digest = hashlib.sha256(encode(tokens).encode()).hexdigest()
        if digest == old['definition_sha256']:
            credit.add(row['rva'])
            continue
        if inverse or alias_inverse:
            in_body = False
            unrenamed = []
            for t in tokens:
                if t == '{':
                    in_body = True
                if IDENTIFIER.fullmatch(t):
                    if t in inverse:
                        t = inverse[t]
                    elif in_body and t in alias_inverse:
                        t = alias_inverse[t]
                unrenamed.append(t)
            if hashlib.sha256(encode(unrenamed).encode()).hexdigest() == old['definition_sha256']:
                credit.add(row['rva'])
                continue
        candidates.append(row)
    if candidates and manifest_path is not None:
        from matching_core import Coff, compare_function, compare_regions, sha
        from shared_code_suffix import function_parts
        from verify_matching import address_correspondences, placed_region
        from windows_tracking import inside, inventory, load_target, pe_inventory

        target, original = load_target(root)
        _, sections = pe_inventory(original)
        config = json.loads((root/'decomp/matching.json').read_bytes())
        manifest = json.loads(Path(manifest_path).read_bytes())
        all_functions = functions if functions is not None else inventory(root)
        fn_by_rva = {f['rva']: f for f in all_functions}
        symbols = address_correspondences(root, target, all_functions, config['global_symbols'])
        coffs = {}
        for row in candidates:
            fn = fn_by_rva.get(row['rva'])
            item = manifest.get('objects', {}).get(row['owner'])
            if not fn or not item or not item.get('sha256') or item.get('producer_kind') == 'vendor_archive':
                continue
            if not fn.get('code_ranges'):
                continue
            if (len(fn['code_ranges']) != 1 or fn['code_ranges'][0]['rva'] != fn['rva']) and hex(fn['rva']) not in config.get('object_regions', {}):
                continue
            try:
                obj_path = inside(root, item['object'])
                raw = obj_path.read_bytes()
                if sha(raw) != item['sha256']:
                    continue
                if item['object'] not in coffs:
                    coffs[item['object']] = Coff(raw)
                parts = function_parts(fn, all_functions, config)
                original_regions = []
                rebuilt_regions = []
                mapped = dict(symbols)
                for name, region, _ in parts:
                    rva, size = region['rva'], region['byte_size']
                    section = next((s for s in sections if s['rva'] <= rva and rva + size <= s['rva'] + s['raw_size']), None)
                    if section is None:
                        raise ValueError('Original extent is not file backed')
                    va = int(target['image_base'], 16) + rva
                    rebuilt, mapped = placed_region(coffs[item['object']], name, va, size, mapped)
                    offset = section['raw_offset'] + rva - section['rva']
                    original_regions.append((va, original[offset:offset + size]))
                    rebuilt_regions.append(rebuilt)
                if len(original_regions) == 1:
                    cmp_result = compare_function(original_regions[0][1], rebuilt_regions[0][0],
                                                  original_regions[0][0], rebuilt_regions[0][1], mapped)
                else:
                    cmp_result = compare_regions(original_regions, rebuilt_regions, mapped)
                if cmp_result.get('state') == 'relocation_match':
                    credit.add(row['rva'])
            except ValueError:
                continue
    return credit


def pending_reviews(baseline, rows, inherited, accepted):
    # Every new C conversion needs its own behavioral verdict, including an edit
    # to a previously inherited C definition. Existing unreviewed C stays open.
    needs_review = {r['rva'] for r in baseline if r['form'] != 'c' or
                    Path(r['owner']).suffix == '.cpp' or r['state'] in ('exact_function', 'relocation_match')}
    pending = needs_review - inherited - set(accepted)
    return sorted(r['rva'] for r in rows if r['rva'] in pending
                  and r['form'] == 'c' and Path(r['owner']).suffix == '.c')
