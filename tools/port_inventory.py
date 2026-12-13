"""Production source inventory and the C implementations qualified before the cutover."""
import hashlib
from pathlib import Path
import re

from port_records import encode, read_rows
from source_audit import definitions
from source_forms import implementation_forms

# Preserve literals and token boundaries while ignoring whitespace and comments.
TOKENS = re.compile(r"""//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\.\.\.|>>=|<<=|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[+*/%&|^=<>!-]=|##|\w+|[^\s]""", re.S)


def definition_digests(text):
    result = {}
    for entry in definitions(text, include_offsets=True):
        if 'body_span' not in entry:
            continue
        start, end = entry['body_span']
        # Keep original spelling, including literals and operators.
        body = text[start:end]
        tokens = [t for t in TOKENS.findall(entry['declaration'] + body)
                  if not t.startswith(('//', '/*'))]
        result[entry['symbol']] = hashlib.sha256(encode(tokens).encode()).hexdigest()
    return result


def source_rows(root, functions):
    forms = implementation_forms(root, functions)
    return [dict(rva=f['rva'], symbol=f['symbol_name'], owner=f['source_path'],
                 original_bytes=sum(r['byte_size'] for r in f['code_ranges']),
                 form=forms[f['rva']]['form']) for f in functions]


def inherited_credit(root, rows):
    records = {r['rva']: r for r in read_rows(root/'tracking/inherited_c.jsonl')}
    owners = {}
    credit = set()
    for row in rows:
        old = records.get(row['rva'])
        if not old or row['form'] != 'c' or Path(row['owner']).suffix != '.c':
            continue
        owner = row['owner']
        if owner not in owners:
            owners[owner] = definition_digests((root/owner).read_text(encoding='utf-8-sig'))
        if owners[owner].get(row['symbol']) == old['definition_sha256']:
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
