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


def inherited_credit(root, rows):
    records = {r['rva']: r for r in read_rows(root/'tracking/inherited_c.jsonl')}
    inverse, alias_inverse = load_rename_inverse(root)
    owners = {}
    credit = set()
    for row in rows:
        old = records.get(row['rva'])
        if not old or row['form'] != 'c' or Path(row['owner']).suffix != '.c':
            continue
        owner = row['owner']
        if owner not in owners:
            owners[owner] = definition_tokens((root/owner).read_text(encoding='utf-8-sig'))
        tokens = owners[owner].get(row['symbol'])
        if tokens is None:
            continue
        digest = hashlib.sha256(encode(tokens).encode()).hexdigest()
        if digest == old['definition_sha256']:
            credit.add(row['rva'])
        elif inverse or alias_inverse:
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
    return credit


def pending_reviews(baseline, rows, inherited, accepted):
    # Every new C conversion needs its own behavioral verdict, including an edit
    # to a previously inherited C definition. Existing unreviewed C stays open.
    needs_review = {r['rva'] for r in baseline if r['form'] != 'c' or
                    Path(r['owner']).suffix == '.cpp' or r['state'] in ('exact_function', 'relocation_match')}
    pending = needs_review - inherited - set(accepted)
    return sorted(r['rva'] for r in rows if r['rva'] in pending
                  and r['form'] == 'c' and Path(r['owner']).suffix == '.c')
