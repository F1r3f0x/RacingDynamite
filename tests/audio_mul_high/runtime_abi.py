"""Read the unchanged compiler shift helper from the authorized locked CRT.

This is runtime provenance, with no game-source credit or payload replacement.
"""
import hashlib
import json
from pathlib import PureWindowsPath


def shift_helper(root):
    from build_directplay_imports import archive_records
    from matching_build import toolchain
    from matching_core import Coff
    sha = lambda data: hashlib.sha256(data).hexdigest()
    relative = 'lib/LIBC.LIB'
    locked = json.loads((root/'decomp/toolchain.lock.json').read_bytes())['files'][relative]
    raw = (toolchain(root)/relative).read_bytes()
    if sha(raw) != locked:
        raise ValueError('Changed authorized runtime archive')
    members = list(archive_records(raw))
    names = next(data for _, name, data in members if name == b'//')
    found = []
    for offset, name, member in members:
        if member[:2] != b'\x4C\x01' or b'__aullshr\0' not in member:
            continue
        obj = Coff(member)
        defined = [s for s in obj.symbols.values() if s['storage'] == 2 and s['section'] > 0]
        if not any(s['name'] == '__aullshr' for s in defined):
            continue
        if (len(defined) != 1 or defined[0]['value'] != 0 or defined[0]['section'] != 1
                or len(obj.sections) != 2 or obj.sections[1]['size'] != 0
                or any(section['relocations'] for section in obj.sections)):
            raise ValueError('Unexpected runtime shift boundary')
        code = obj.sections[0]['data']
        if (sha(member) != '3a6993f73f1c6f01677c13346ef5eb4b47bcddd109802c78fb350340e9b4989c'
                or sha(code) != '909b1a39b7337f2fa8d8626167f578bf92643cf163ee37f401893b5b813db166'
                or len(code) != 31):
            raise ValueError('Unreviewed compiler shift helper')
        resolved = names[int(name[1:]):].split(b'\0', 1)[0].decode('ascii')
        found.append((code, dict(library=relative, library_sha256=locked,
            archive_offset=offset, member=resolved, member_basename=PureWindowsPath(resolved).name,
            member_sha256=sha(member), symbol='__aullshr', code_bytes=len(code), code_sha256=sha(code),
            abi='EDX:EAX input, CL shift count; EDX:EAX result, normal RET; nonvolatile registers preserved; flags and ECX caller-clobbered',
            source_credit=0)))
    if len(found) != 1:
        raise ValueError('Ambiguous or missing runtime shift definition')
    return found[0]
