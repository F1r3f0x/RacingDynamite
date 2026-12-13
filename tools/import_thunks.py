"""Bind the three original SDK import-thunk groups and check their places in .text."""
import struct
import pefile

from import_library_order import ORDERED_ARCHIVE_STEM

GROUPS = ((0x4664c, 22), (0x77570, 82), (0x78778, 10))
SIZE = 6


def relocated_operands(image):
    return {entry.rva for block in image.DIRECTORY_ENTRY_BASERELOC
            for entry in block.entries if entry.type == 3}


def jump_slot(image, rva, relocations):
    section = image.get_section_by_rva(rva)
    if (section is None or section.Name.rstrip(b'\0') != b'.text' or
            not section.Characteristics & 0x20000000 or
            rva + SIZE > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData)):
        raise ValueError('Import thunk outside executable .text')
    body = image.get_data(rva, SIZE)
    if len(body) != SIZE or body[:2] != b'\xff\x25' or rva + 2 not in relocations:
        raise ValueError('Expected an absolute indirect JMP with a HIGHLOW operand')
    return struct.unpack_from('<I', body, 2)[0] - image.OPTIONAL_HEADER.ImageBase


def authenticate(original, slots, definitions):
    image = pefile.PE(data=original)
    relocs = relocated_operands(image)
    names = {rva: symbol.removeprefix('__imp_') for symbol, rva in slots.items()}
    seen = set()
    rows = []
    for start, count in GROUPS:
        for rva in range(start, start + count * SIZE, SIZE):
            slot = jump_slot(image, rva, relocs)
            symbol = names.get(slot)
            if symbol is None or slot in seen:
                raise ValueError('Foreign or repeated original import thunk target')
            if definitions.get(symbol, {}).get('va') != image.OPTIONAL_HEADER.ImageBase + rva:
                raise ValueError('Import thunk correspondence differs: ' + symbol)
            seen.add(slot)
            rows.append(dict(symbol=symbol, rva=rva, byte_size=SIZE, slot_rva=slot))
    if len(seen) != len(slots):
        raise ValueError('Original thunk groups do not cover the import slots')
    return rows


def merged_regions(recipe, thunks):
    rows = sorted(recipe['regions'] + thunks, key=lambda row: row['rva'])
    for left, right in zip(rows, rows[1:]):
        if left['rva'] + left['byte_size'] > right['rva']:
            raise ValueError('Import thunk overlaps an authenticated code extent')
    if len({r['symbol'] for r in rows}) != len(rows):
        raise ValueError('Duplicate symbol in combined code order')
    return rows


def verify_linked(linked, symbols, rows, thunks, slot_delta):
    image = pefile.PE(data=linked)
    relocs = relocated_operands(image)
    positions = [symbols[row['symbol']]['address'] for row in rows]
    if any(a >= b for a, b in zip(positions, positions[1:])):
        raise ValueError('Linked import thunks violate original code order')
    group_starts = {rva for rva, _ in GROUPS}
    previous = None
    for row in thunks:
        symbol = row['symbol']
        record = symbols[symbol]
        rva = record['address'] - image.OPTIONAL_HEADER.ImageBase
        if (not record['function'] or not record['owner'].startswith(ORDERED_ARCHIVE_STEM + ':') or
                jump_slot(image, rva, relocs) != row['slot_rva'] + slot_delta):
            raise ValueError('Linked import thunk owner or target differs: ' + symbol)
        if row['rva'] not in group_starts and rva != previous + SIZE:
            raise ValueError('Linked import thunk group is not contiguous')
        previous = rva
    return dict(verified_thunks=len(thunks), verified_bytes=len(thunks) * SIZE,
                contiguous_groups=len(GROUPS), ordered_functions_and_thunks=len(rows))
