"""Keep the pinned import members and reproduce both PE import tables and their name pool."""
import os
import re
import struct
import subprocess

from build_directplay_imports import archive_records
from matching_build import windows_path
from matching_core import Coff

ORDERED_ARCHIVE_STEM = "ordered"


def order_archive(raw, recipe, ordinal_bindings):
    """Set archive member sort keys for LINK's .idata$4 and .idata$5 contributions."""
    ordinals = {(row['dll'], row['ordinal']): '__imp_' + row['symbol'] for row in ordinal_bindings}
    wanted = {}
    for descriptor in recipe['descriptors']:
        dll = descriptor['dll']
        for index, item in enumerate(descriptor['imports']):
            # Ordinals have no hint/name record. Request them together before the DLL name.
            key = item['name'] or ordinals[(dll, item['ordinal'])]
            position = item['name_rva'] if item['name'] is not None else descriptor['name_rva']
            wanted[dll, key] = index, position, item['iat_rva']
    output = bytearray(raw)
    slots = {}
    found = set()
    requests = []
    terminators = {d['dll']: len(d['imports']) for d in recipe['descriptors']}
    seen_terminators = set()
    for offset, member_name, member in archive_records(raw):
        if member_name in (b'/', b'//'):
            continue
        dll = member_name.decode('ascii').removesuffix('/')
        if dll not in terminators or len(member) < 20:
            raise ValueError('Unexpected import archive member: ' + dll)
        if struct.unpack_from('<H', member, 16)[0]:
            continue  # Legacy DLL descriptor, kept under its original member name.
        rank = None
        for definition in Coff(member).symbols.values():
            if definition['storage'] != 2 or definition['section'] <= 0:
                continue
            symbol = definition['name']
            if symbol == '\x7f' + dll.removesuffix('.dll') + '_NULL_THUNK_DATA':
                if dll in seen_terminators:
                    raise ValueError('Duplicate import terminator for ' + dll)
                seen_terminators.add(dll)
                rank = terminators[dll]
                continue
            match = re.fullmatch(r'__imp__([A-Za-z_]\w*)@\d+', symbol)
            if match is None:
                continue
            key = (dll, symbol) if (dll, symbol) in wanted else (dll, match[1])
            if key not in wanted:
                continue
            if key in found or rank is not None:
                raise ValueError('Ambiguous import member: ' + symbol)
            found.add(key)
            rank, position, slots[symbol] = wanted[key]
            requests.append((position, rank, symbol))
        if rank:
            # Keep the first member's DLL name for the descriptor's section reference.
            # Sort subsequent thunks by slot, with the zero terminator last.
            width = len(str(terminators[dll]))
            name = (dll + str(rank).zfill(width) + '/').encode('ascii')
            if len(name) > 16:
                raise ValueError('Import sort key exceeds short member name')
            output[offset:offset + 16] = name.ljust(16)
    if found != wanted.keys() or seen_terminators != terminators.keys():
        raise ValueError('Missing import member or DLL terminator')
    for d in recipe['descriptors']:
        requests.append((d['name_rva'], len(d['imports']), '__IMPORT_DESCRIPTOR_' + d['dll'].removesuffix('.dll')))
    return bytes(output), ['/INCLUDE:' + symbol for _, _, symbol in sorted(requests)], slots


def build(compiler, libraries, recipe, ordinal_bindings, directory, env):
    merged = directory / 'merged-imports.lib'
    ordered = directory / (ORDERED_ARCHIVE_STEM + '.lib')
    log = directory / 'merge-imports.log'
    cmd = ([] if os.name == 'nt' else ['wine']) + [str(compiler / 'bin/LIB.EXE'), '/NOLOGO',
            '/OUT:' + windows_path(merged), *(windows_path(p) for p in libraries)]
    with log.open('wb') as stream:
        subprocess.run(cmd, cwd=directory, env=env, stdout=stream, stderr=subprocess.STDOUT, check=True)
    raw, args, slots = order_archive(merged.read_bytes(), recipe, ordinal_bindings)
    ordered.write_bytes(raw)
    return ordered, args, slots, [merged, log]
