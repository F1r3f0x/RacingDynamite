"""Verify the 16-byte entry alignment of the complete LISA .text range."""

import struct

import pefile

from linked_code import function_symbols
from matching_core import Coff, compare_function

SOURCES = {
    'decomp/src/lisa3d.c', 'decomp/src/lisa_object_visibility.c', 'decomp/src/lisa_palette_filters.c',
}
GROUPS = (
    (0x466d0, 0x4b560, 33),
    (0x4b5e0, 0x4b980, 4),
    (0x4c2e0, 0x4f070, 18),
    (0x50f90, 0x512e0, 2),
    (0x516f0, 0x51730, 2),
)
ALIGNMENT = 16


def original_groups(recipe, original):
    image = pefile.PE(data=original, fast_load=True)
    groups = []
    for first, last, count in GROUPS:
        rows = [row for row in recipe['regions'] if first <= row['rva'] <= last]
        if len(rows) != count or rows[0]['rva'] != first or rows[-1]['rva'] != last:
            raise ValueError('Incomplete original LISA alignment group')
        previous_end = first
        for row in rows:
            rva, size = row['rva'], row['byte_size']
            section = image.get_section_by_rva(rva)
            gap = rva - previous_end
            if (row['source'] not in SOURCES or section is None or
                    section.Name.rstrip(b'\0') != b'.text' or
                    rva + size > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize) or
                    rva != (previous_end + ALIGNMENT - 1) & -ALIGNMENT or
                    image.get_data(previous_end, gap) != b'\xcc' * gap):
                raise ValueError('Original LISA entry alignment differs: ' + row['symbol'])
            previous_end = rva + size
        groups.append(rows)
    return groups


def align_object(raw, source, groups, original, addresses):
    """Configure LINK padding through COFF alignment flags, preserving code and extents."""
    image = pefile.PE(data=original, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    coff = Coff(raw)
    definitions = {s['name']: s['section'] - 1 for s in function_symbols(coff)}
    aligned = bytearray(raw)
    rewrites = {}
    for group in groups:
        for row in group:
            if row['source'] != source:
                continue
            name, rva, size = row['symbol'], row['rva'], row['byte_size']
            code, refs = coff.function(name)
            index = definitions[name]
            header = 20 + 40 * index
            flags = coff.sections[index]['flags']
            alignment = (flags >> 20) & 15
            expected = image.get_data(rva, size)
            if (coff.take(header, 8) != b'.text\0\0\0' or alignment not in (1, 5) or
                    compare_function(expected, code, base + rva, refs, addresses)['state'] != 'relocation_match'):
                raise ValueError('LISA alignment requires a complete matching .text body: ' + name)
            if alignment != 5:
                struct.pack_into('<I', aligned, header + 36, (flags & ~0x00f00000) | 0x00500000)
                rewrites[name] = dict(original_rva=rva, compiler_alignment=1, linker_alignment=ALIGNMENT)
    return bytes(aligned), rewrites


def verify_linked(groups, linked, symbols):
    image = pefile.PE(data=linked, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    results = []
    for group in groups:
        first = group[0]
        anchor = symbols[first['symbol']]['address'] - base
        previous_end = anchor
        gap_bytes = 0
        for row in group:
            name = row['symbol']
            record = symbols[name]
            rva = record['address'] - base
            expected = anchor + row['rva'] - first['rva']
            section = image.get_section_by_rva(rva)
            gap = rva - previous_end
            if (rva != expected or rva % ALIGNMENT or not record['function'] or
                    section is None or section.Name.rstrip(b'\0') != b'.text' or gap < 0 or
                    image.get_data(previous_end, gap) != b'\xcc' * gap):
                raise ValueError('Linked LISA entry spacing or padding differs: ' + name)
            gap_bytes += gap
            previous_end = rva + row['byte_size']
        results.append(dict(original_rva=first['rva'], linked_rva=anchor, entries=len(group),
                            verified_gap_bytes=gap_bytes, verified_extent=previous_end - anchor))
    return results
