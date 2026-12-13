"""Conservative C source inventory; not a compiler or proof of behavior."""
import re
from pathlib import Path

def masked(text):
    return re.sub(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                  lambda m: ''.join('\n' if c == '\n' else ' ' for c in m[0]), text, flags=re.S)

def definitions(text, *, include_offsets=False):
    clean = masked(text)
    pattern = (r'(?m)^[ \t]*(?:__declspec\s*\([^()]*\)\s*)*'
               r'(?:[A-Za-z_]\w*[ \t\n*]+)+([A-Za-z_]\w*)[ \t]*\([^;{}]*\)[ \t\n]*\{')
    result = []
    for m in re.finditer(pattern, clean):
        name = m[1]
        if name in {'if', 'while', 'for', 'switch'}:
            continue
        depth, end = 1, m.end()
        while depth and end < len(clean):
            depth += (clean[end] == '{') - (clean[end] == '}')
            end += 1
        body = clean[m.end():end-1]
        reduced = re.sub(r'\(void\)\s*\w+\s*;', '', body).strip()
        stub = not reduced or bool(re.fullmatch(r'return\s+(?:[-+]?\d+(?:\.\d+)?|NULL)\s*;', reduced))
        # Attributes can precede the return type and are outside the definition
        # regex. Collect only adjacent attributes, never a previous function.
        before, attributes = clean[:m.start()].rstrip(), []
        while attribute := re.search(r'__declspec\s*\([^()]*\)\s*$', before):
            attributes.insert(0, attribute[0])
            before = before[:attribute.start()].rstrip()
        result.append({'symbol': name, 'line': text.count('\n', 0, m.start())+1,
                       'body': body, 'stub_candidate': stub,
                       'declaration': ' '.join(attributes)+' '+m[0]})
        if include_offsets:
            result[-1]['body_span'] = (m.end(), end-1)
        # MSVC native SEH filters can be register-frame entries inside a C function.
        if '@nested' in text and '@nested' in text[m.end():end-1]:
            for entry in re.finditer(r'(?m)^([A-Za-z_]\w*):\s*__asm\s*\{([^{}]+)\}', body):
                label = m.end() + entry.start()
                comment = (r'/\*\s*@original\s+' + re.escape(entry[1]) +
                           r'\s+\((?:(?!\*/).)*?@nested\s+' + re.escape(name) + r'\s*\*/\s*$')
                if re.search(comment, text[m.end():label], re.S):
                    result.append({'symbol': entry[1], 'line': text.count('\n', 0, label)+1,
                                   'body': entry[2], 'stub_candidate': not entry[2].strip()})
    return result

def source_inventory(root):
    files = {}
    for directory in ('src', 'include', 'decomp/src', 'decomp/include'):
        for p in sorted((root / directory).rglob('*')):
            if p.suffix in ('.c', '.h'):
                text = p.read_text(encoding='utf-8', errors='replace')
                files[p.relative_to(root).as_posix()] = (text, definitions(text))
    return files

def annotations(text):
    result = {}
    # Accept existing file-level named provenance blocks; require named records.
    for m in re.finditer(r'@original\s+(\w+)\s*([^\n]*)', text):
        address = re.search(r'0x[0-9a-fA-F]+', m[2])
        end = text.find('@original', m.end())
        region = text[m.end():end if end >= 0 else len(text)]
        fidelity = re.search(r'@fidelity\s+(\w+)', region)
        result[m[1]] = (address[0].lower() if address else None, fidelity[1] if fidelity else None)
    return result
