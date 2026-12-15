"""Verify the original and linked CRT power entry and its dispatch operands."""
from hashlib import sha256
import struct

import pefile

from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff
from vendor_runtime import game_map

MEMBER_OFFSET = 814204
MEMBER_SHA256 = '8526c4c7cfa87443fbc122407ffba8059ce4a42f619cb906b9345d7a6d78497b'


class PowerEntry:
    def __init__(self, root, original):
        archive = (toolchain(root) / 'lib/LIBC.LIB').read_bytes()
        member, = [raw for offset, _name, raw in archive_records(archive) if offset == MEMBER_OFFSET]
        if sha256(member).hexdigest() != MEMBER_SHA256:
            raise ValueError('Unexpected CRT power entry member')
        obj = Coff(member)
        symbol, = [item for item in obj.symbols.values() if item['name'] == '__CIpow']
        text = obj.sections[symbol['section'] - 1]
        offset = symbol['value']
        self.body = text['data'][offset:offset+10]
        refs = [(i-offset, name, kind) for i, name, kind in text['relocations'] if offset <= i < offset + 10]
        if refs != [(1, '__OP_POWjmptab', 6), (6, '__cintrindisp2', 20)]:
            raise ValueError('Unexpected CRT power entry operands')
        entry = 0x46a9a2
        if original[entry-0x400000:entry-0x400000+10] != self.bind(entry, 0x4bc5e4, 0x46ce60):
            raise ValueError('Original CRT power dispatch differs')

    def bind(self, entry, table, dispatch):
        body = bytearray(self.body)
        struct.pack_into('<I', body, 1, table)
        struct.pack_into('<i', body, 6, dispatch - (entry + 10))
        return bytes(body)

    def verify_linked(self, image, map_path):
        symbols = game_map(map_path.read_text())
        entry, table, dispatch = [symbols[name] for name in ('__CIpow', '__OP_POWjmptab', '__cintrindisp2')]
        expected = ['LIBC:87ctran.obj', 'LIBC:87tran.obj', 'LIBC:87cdisp.obj']
        if [item['owner'].lower() for item in (entry, table, dispatch)] != [name.lower() for name in expected]:
            raise ValueError('Unexpected CRT power dispatch owners')
        code = self.bind(entry['address'], table['address'], dispatch['address'])
        pe = pefile.PE(str(image), fast_load=True)
        rva = entry['address'] - pe.OPTIONAL_HEADER.ImageBase
        if pe.get_data(rva, len(code)) != code:
            raise ValueError('Linked CRT power dispatch differs')
        return dict(owner=entry['owner'], rva=rva, body_sha256=sha256(code).hexdigest())
