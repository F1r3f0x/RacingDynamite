"""Conservative source-form inventory, separate from machine-code matching.

This is lexical accounting, not recovery of the original source language or a
proof that a function's callees contain no assembly. Empty scheduling barriers
count as inline assembly. Macro uncertainty must never inflate C-only progress.
"""
import re
import subprocess
from collections import Counter

from source_audit import definitions, masked

FORMS = ('c', 'hybrid', 'assembly', 'unknown')
LABELS = dict(c='C/C++ without inline assembly', hybrid='C/C++ with inline assembly',
              assembly='Assembly body', unknown='Unknown source form')
ASM = re.compile(r'\b(?:__asm|_asm|asm)\b')
NAKED = re.compile(r'__declspec\s*\(\s*naked\s*\)')
WORDS = re.compile(r'\b[A-Za-z_]\w*\b')


def tainted_names(texts):
    """Union conditional macro definitions and propagate assembly-bearing helpers.

    Headers may have inactive alternatives; retaining their taint is conservative.
    Ordinary calls to out-of-line assembly functions do not taint their C caller.
    """
    replacements, naked = {}, set()
    for text in texts:
        clean = masked(text).replace('\\\n', ' ')
        for match in re.finditer(r'(?m)^\s*#\s*define\s+(\w+)(?:\([^\n]*?\))?[^\S\n]*(.*)$', clean):
            replacements.setdefault(match[1], []).append(match[2])
        for function in definitions(text):
            declaration = function.get('declaration', '')
            if re.search(r'\b(?:inline|__inline|__forceinline)\b', declaration):
                replacements.setdefault(function['symbol'], []).append(function['body'])
    assembly = set()
    changed = True
    while changed:
        previous = (len(assembly), len(naked))
        for name, bodies in replacements.items():
            for body in bodies:
                words = set(WORDS.findall(body))
                if NAKED.search(body) or words & naked:
                    naked.add(name)
                if ASM.search(body) or words & (assembly | naked):
                    assembly.add(name)
        changed = previous != (len(assembly), len(naked))
    return assembly, naked


def classify(definition, taint=(frozenset(), frozenset())):
    declaration = definition.get('declaration')
    if declaration is None:
        return 'unknown'
    assembly, naked = taint
    if NAKED.search(declaration) or set(WORDS.findall(declaration)) & naked:
        return 'assembly'
    body = definition['body']
    if ASM.search(body) or set(WORDS.findall(body)) & (assembly | naked):
        return 'hybrid'
    return 'c'


def forms_from_texts(functions, texts):
    taint = tainted_names(texts.values())
    parsed = {}
    for source, text in texts.items():
        parsed[source] = {}
        for definition in definitions(text):
            parsed[source].setdefault(definition['symbol'], []).append(definition)
    result = {}
    for function in functions:
        source = function.get('source_path')
        candidates = parsed.get(source, {}).get(function['symbol_name'], [])
        if source and source.endswith('.asm') and source in texts:
            form, reason = 'assembly', 'Assembly translation unit'
        elif len(candidates) == 1:
            form = classify(candidates[0], taint)
            reason = ('Lexical source form; includes assembly-bearing macros and inline helpers; '
                      'does not certify original-source recovery')
        else:
            form, reason = 'unknown', 'Missing or ambiguous source definition'
        result[function['rva']] = dict(form=form, label=LABELS[form], reason=reason)
    return result


def implementation_forms(root, functions):
    paths = sorted(p for p in (root/'decomp').rglob('*')
                   if p.is_file() and p.suffix in ('.c', '.cpp', '.h', '.asm'))
    return forms_from_texts(functions, {p.relative_to(root).as_posix():
                                      p.read_text(encoding='utf-8-sig') for p in paths})


def revision_forms(root, revision, functions):
    """Read the committed sources in one git batch, independently of the worktree."""
    paths = subprocess.check_output(['git', '-C', str(root), 'ls-tree', '-rz', '--name-only',
                                     revision, '--', 'decomp']).decode().split('\0')
    paths = [p for p in paths if p.endswith(('.c', '.cpp', '.h', '.asm'))]
    if any('\n' in p or '\r' in p for p in paths):
        raise ValueError('Unsupported source path in source-form baseline')
    raw = subprocess.check_output(['git', '-C', str(root), 'cat-file', '--batch'],
                                  input=''.join(revision+':'+p+'\n' for p in paths).encode())
    texts, position = {}, 0
    for path in paths:
        end = raw.index(b'\n', position)
        header = raw[position:end].split()
        if len(header) != 3 or header[1] != b'blob':
            raise ValueError('Missing source-form baseline blob: '+path)
        size = int(header[2]); position = end+1
        texts[path] = raw[position:position+size].decode('utf-8-sig')
        position += size
        if raw[position:position+1] != b'\n':
            raise ValueError('Truncated source-form baseline blob')
        position += 1
    if position != len(raw):
        raise ValueError('Unexpected source-form baseline output')
    return forms_from_texts(functions, texts)


def regressed_forms(previous, current):
    rank = dict(c=0, hybrid=1, assembly=2, unknown=3)
    return [rva for rva, old in previous.items()
                 if old['form'] != 'unknown' and
                 rank[current.get(rva, {}).get('form', 'unknown')] > rank[old['form']]]


def enforce_c_first(previous, current):
    regressed = regressed_forms(previous, current)
    if regressed:
        raise ValueError('Accepted source forms regressed toward assembly or became unknown: '+
                         ', '.join(hex(rva) for rva in sorted(regressed)))


def summarize(functions, union_size):
    result = {}
    for form in FORMS:
        rows = [f for f in functions if f['implementation']['form'] == form]
        matched = [f for f in rows if f['matching']['state'] == 'relocation_match']
        result[form] = dict(functions=len(rows), matching_functions=len(matched),
                            matching_states=dict(sorted(Counter(f['matching']['state'] for f in rows).items())),
                            matched_code_bytes=union_size([(r['rva'], r['byte_size'])
                                                          for f in matched for r in f['code_ranges']]))
    return result
