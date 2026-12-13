"""Authenticate the unchanged LIBC error mapper and its complete local data.

The private table is bound through the member's real code relocations, not a
payload search or an invented map symbol. No archive object is emitted/linked.
"""
import json
import struct

import pefile

from build_directplay_imports import archive_records
from linked_code import placement
from linked_private import fixups
from matching_build import toolchain
from matching_core import Coff, compare_function, sha
from vendor_file_runtime import writable_zero
from windows_debug import FPO, debug_overlay
from windows_tracking import inside, inventory

TARGET_SHA = '7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
LIBRARY_SHA = '2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370'
MEMBER_OFFSET = 144872
MEMBER_SHA = '568aa6eb64b7461ff1145079e7acfdffcfc1d5deb5442814bc43d6304f95b822'
CODE_SHA = '887f92f8a29ef270057ca6aad04c4529b4ca3b059f77a2fc91b14ec6830fa1de'
TABLE_SHA = 'dc5aaf854d47b0fa4deddacb6ff02e9a7d99cb1ac06c16e03e587d4599067fbe'
FUNCTION, LOCAL, OWNER = '__dosmaperr', '_errtable$S7806', 'LIBC:dosmap.obj'
RVA, CODE_BYTES, TABLE_VA, TABLE_BYTES = 0x6f8e0, 105, 0x4bc210, 360
ERRORS = {'_errno': 0x4bb0b0, '__doserrno': 0x4bb0b4}
RELOCATIONS = [(7, LOCAL, 6), (13, '__doserrno', 6), (27, LOCAL, 6),
               (45, '_errno', 6), (57, LOCAL, 6), (62, '_errno', 6),
               (85, '_errno', 6), (96, '_errno', 6)]
ADDENDS = [0, 0, 360, 0, 4, 0, 0, 0]


def validate_member(raw):
    if sha(raw) != MEMBER_SHA:
        raise ValueError('System-error mapper requires the complete locked dosmap.obj')
    c = Coff(raw)
    code, refs = c.function(FUNCTION)
    if (len(c.sections) != 3 or len(code) != CODE_BYTES or refs != RELOCATIONS or
            [struct.unpack_from('<I', code, off)[0] for off, _, _ in refs] != ADDENDS or
            [s['aux'].rstrip(b'\0') for s in c.symbols.values() if s['storage'] == 103] != [b'dosmap.c']):
        raise ValueError('System-error member source, extent or relocation identities differ')
    data, text, frame = c.sections
    if (c.take(20, 8).rstrip(b'\0') != b'.data' or data['size'] != TABLE_BYTES or
            data['flags'] != 0xc0400040 or data['relocations'] or sha(data['data']) != TABLE_SHA or
            text['flags'] != 0x60501020 or frame['flags'] != 0x42101048 or
            frame['relocations'] != [(0, FUNCTION, 7)] or
            frame['data'] != FPO.pack(0, CODE_BYTES, 0, 1, 0)):
        raise ValueError('System-error member complete data/code/frame contributions differ')
    local = [s for s in c.symbols.values() if s['name'] == LOCAL]
    undefined = [s for s in c.symbols.values() if s['section'] == 0]
    if (len(local) != 1 or local[0]['section'] != 1 or local[0]['value'] or
            local[0]['storage'] != 3 or local[0]['type'] or
            {s['name'] for s in undefined} != set(ERRORS) or len(undefined) != 2 or
            any(s['storage'] != 2 or s['type'] or s['value'] or s['aux'] for s in undefined)):
        raise ValueError('System-error member local/undefined data identities differ')
    return c


def member(root):
    library = (toolchain(root) / 'lib/LIBC.LIB').read_bytes()
    if sha(library) != LIBRARY_SHA:
        raise ValueError('System-error mapper library provenance differs')
    matches = [raw for off, _, raw in archive_records(library) if off == MEMBER_OFFSET]
    if len(matches) != 1:
        raise ValueError('Missing or ambiguous locked system-error member')
    return validate_member(matches[0])


def stored_data(image, address, size):
    rva = address - image.OPTIONAL_HEADER.ImageBase
    section = image.get_section_by_rva(rva)
    if (section is None or section.Name.rstrip(b'\0') != b'.data' or
            section.Characteristics != 0xc0000040 or
            rva + size > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize)):
        raise ValueError('System-error data must be completely file-backed writable data')
    data = image.get_data(rva, size)
    if len(data) != size:
        raise ValueError('Truncated system-error data')
    return data


def operand(image, rva):
    try:
        data = image.get_data(rva, 4)
    except pefile.PEFormatError as error:
        raise ValueError('Unmapped system-error HIGHLOW operand') from error
    if len(data) != 4:
        raise ValueError('Truncated system-error HIGHLOW operand')
    return struct.unpack('<I', data)[0]


def original_bindings(root, original):
    if sha(original) != TARGET_SHA:
        raise ValueError('System-error original image identity differs')
    rows = [f for f in inventory(root) if f['rva'] == RVA]
    if len(rows) != 1:
        raise ValueError('Missing or ambiguous original system-error runtime identity')
    f = rows[0]
    if (f['symbol_name'] != 'Crt_MapSystemError' or f['classification'] != 'crt' or
            f['analysis_stage'] != 'analyzed' or f['source_path'] is not None or
            f.get('runtime_provider') != 'docs/ghidra/windows_manual_crt_retirement.md' or
            f['abi'] != 'void __cdecl (unsigned long)' or f['routine_sha256'] != CODE_SHA or
            f['byte_size'] != CODE_BYTES or f['code_ranges'] != [dict(rva=RVA, byte_size=CODE_BYTES)] or
            not inside(root, f['evidence_path']).is_file()):
        raise ValueError('Original system-error runtime ownership, ABI or whole range differs')
    definitions = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
    for name, address in ERRORS.items():
        d = definitions.get(name)
        if not d or d['va'] != address or not inside(root, d['evidence']).is_file():
            raise ValueError('Original system-error global binding differs: ' + name)
    return f


def lane(raw, address, coff, errors, records=None):
    image = pefile.PE(data=raw)
    base = image.OPTIONAL_HEADER.ImageBase
    rva = address - base
    section = image.get_section_by_rva(rva)
    if (image.FILE_HEADER.Machine != 0x14c or image.OPTIONAL_HEADER.Magic != 0x10b or
            section is None or section.Name.rstrip(b'\0') != b'.text' or
            section.Characteristics != 0x60000020 or
            rva + CODE_BYTES > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize)):
        raise ValueError('System-error code must be complete file-backed i386 text')
    actual = image.get_data(rva, CODE_BYTES)
    code, refs = coff.function(FUNCTION)
    relocated = {i for off, _, _ in refs for i in range(off, off + 4)}
    if len(actual) != CODE_BYTES or any(a != b for i, (a, b) in enumerate(zip(actual, code)) if i not in relocated):
        raise ValueError('Complete system-error mapper instruction bytes differ')
    highlow = fixups(image, raw)
    expected = {rva + off for off, _, _ in refs}
    if {site for site in highlow if rva - 3 <= site < rva + CODE_BYTES} != expected:
        raise ValueError('System-error code HIGHLOW inventory differs')
    # Three independently located local-data operands must agree after their
    # authenticated COFF addends are removed. The one-past operand is separate.
    tables = {operand(image, rva + off) - struct.unpack_from('<I', code, off)[0]
              for off, target, _ in refs if target == LOCAL}
    if len(tables) != 1:
        raise ValueError('System-error table base/addend correspondences differ')
    table = tables.pop()
    if table % 8 or table < base:
        raise ValueError('System-error table alignment/address differs')
    addresses = {LOCAL: table, **errors}
    if compare_function(actual, code, address, refs, addresses)['state'] != 'relocation_match':
        raise ValueError('Complete system-error mapper references differ')
    if sha(stored_data(image, table, TABLE_BYTES)) != TABLE_SHA or stored_data(image, table, TABLE_BYTES) != coff.sections[0]['data']:
        raise ValueError('Complete system-error table bytes differ')
    for name, value in errors.items():
        if value % 4 or stored_data(image, value, 4) != bytes(4):
            raise ValueError('System-error cell initializer differs: ' + name)
        if any(value - base - 3 <= site < value - base + 4 for site in highlow):
            raise ValueError('HIGHLOW overlaps the numeric system-error cell: ' + name)
    if any(table - base - 3 <= site < table - base + TABLE_BYTES for site in highlow):
        raise ValueError('HIGHLOW overlaps the numeric system-error table')
    interior = {site for site in highlow if table <= operand(image, site) < table + TABLE_BYTES}
    if interior != {rva + 7, rva + 57}:
        raise ValueError('System-error table incoming operand inventory differs')
    # Do not count other references to this value: the native one-past address
    # also names __pctype, whose unrelated consumers must remain legitimate.
    if operand(image, rva + 27) != table + TABLE_BYTES:
        raise ValueError('System-error explicit one-past operand differs')
    frame = FPO.unpack(coff.sections[2]['data'])
    frames = [row for row in FPO.iter_unpack(debug_overlay(raw)[2]) if rva <= row[0] < rva + CODE_BYTES]
    if frames != [(rva, *frame[1:])]:
        raise ValueError('System-error complete FPO/argument record differs')
    if records is not None:
        for name, record in records.items():
            if table <= record['address'] < table + TABLE_BYTES and (
                    name != LOCAL or record['owner'] != OWNER or record['function'] or record['address'] != table):
                raise ValueError('Foreign or unexpected map identity overlaps system-error local data')
    return dict(function_va=address, code_bytes=CODE_BYTES, table_va=table,
                table_bytes=TABLE_BYTES, table_sha256=TABLE_SHA,
                interior_operand_vas=sorted(base + site for site in interior),
                one_past_operand_va=address + 27, one_past_value=table + TABLE_BYTES,
                code_highlow_sites=len(expected), frame=list(frames[0]))


def verify_linked(root, original, linked, records):
    original_bindings(root, original)
    c = member(root)
    before = lane(original, 0x400000 + RVA, c, ERRORS)
    if before['table_va'] != TABLE_VA or sha(pefile.PE(data=original).get_data(RVA, CODE_BYTES)) != CODE_SHA:
        raise ValueError('Original system-error code/table placement differs')
    if not {FUNCTION, *ERRORS} <= records.keys():
        raise ValueError('Missing linked system-error function/global identities')
    image = pefile.PE(data=linked)
    placement(image, FUNCTION, records[FUNCTION], CODE_BYTES, OWNER)
    errors = {}
    for name in ERRORS:
        writable_zero(image, records[name], 'LIBC:crt0dat.obj')
        errors[name] = records[name]['address']
    if errors['__doserrno'] != errors['_errno'] + 4:
        raise ValueError('System-error cell relative positions differ')
    after = lane(linked, records[FUNCTION]['address'], c, errors, records)
    return dict(member='LIBC:dosmap.obj', library_sha256=LIBRARY_SHA,
                member_sha256=MEMBER_SHA, original=before, linked=after,
                private_data_binding='Complete locked-member code and all local-data relocations; not a named map symbol',
                table_entries=45, table_interior_incoming_operands=2,
                explicit_one_past_operand_verified=True, source_reconstruction_credit=0,
                archive_objects_extracted_for_linking=0, whole_executable_equality=False)
