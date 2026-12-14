"""Authenticate the two VC4.2 helper bodies used by the voice cursor."""

import hashlib
import json

from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff

# Archive offset, complete member hash, code bytes, complete code hash.
HELPERS = {
    '__allshl': (
        359972, 'f46c0ad30d3b60984020d426c52a2cc8a8d198e2b61f3a47fdd0e2bc43c594c4',
        31, '04614067463d9a7345e7de2955a0c9fb5906c602499fb5df7f220ae231db613b'),
    '__aulldiv': (
        360618, 'c00dac47efe9271e02aeb11a014ecb047233cd78d4249ffa592a5b36ab941aae',
        104, '84d17e172ff5e6bce23b7837cc15439649f685d00b3cdff9cc07cae79a0a88f2'),
}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def locked_helpers(root):
    relative = 'lib/LIBC.LIB'
    lock = json.loads((root / 'decomp/toolchain.lock.json').read_bytes())
    archive = (toolchain(root) / relative).read_bytes()
    if sha(archive) != lock['files'][relative]:
        raise ValueError('Unexpected authorized CRT archive')
    records = {offset: (name, data) for offset, name, data in archive_records(archive)}
    names, = [data for name, data in records.values() if name == b'//']
    result = {}
    for symbol, (offset, member_hash, code_size, code_hash) in HELPERS.items():
        name, member = records[offset]
        if sha(member) != member_hash:
            raise ValueError('Unexpected authorized CRT member: ' + symbol)
        obj = Coff(member)
        public = [(s['name'], s['value'], s['section']) for s in obj.symbols.values()
                  if s['storage'] == 2 and s['section'] > 0]
        text, empty = obj.sections
        code = text['data']
        if (public != [(symbol, 0, 1)] or not text['flags'] & 0x20 or text['relocations']
                or empty['size'] or len(code) != code_size or sha(code) != code_hash):
            raise ValueError('Unexpected authorized CRT boundary: ' + symbol)
        member_path = names[int(name[1:]):].split(b'\0', 1)[0] if name.startswith(b'/') else name
        result[symbol] = (member_path.decode().rsplit('\\', 1)[-1], code)
    return result
