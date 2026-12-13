"""Check the writable HUD rectangle tables and their two original selectors."""
import struct

import pefile

from import_thunks import relocated_operands

TABLES = tuple('_g_raceHudAssetTable' + mode for mode in ('Compact', 'Standard', 'Wide'))
TABLE_SIZE = 36 * 4 * 4
SELECTORS = ((0x1e9b6, 0x1ea03, 0x1ea67), (0x1f436, 0x1f483, 0x1f4e7))


def table_span(pe, addresses, relocations):
    start = addresses[0] - pe.OPTIONAL_HEADER.ImageBase
    size = TABLE_SIZE * len(TABLES)
    section = pe.get_section_by_rva(start)
    if (addresses != [addresses[0] + i * TABLE_SIZE for i in range(len(TABLES))] or
            section is None or section.Name.rstrip(b'\0') != b'.data' or
            section.Characteristics != 0xc0000040 or
            start + size > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData) or
            any(start <= r < start + size for r in relocations)):
        raise ValueError('HUD rectangle tables must be contiguous file-backed scalars in writable .data')
    return pe.get_data(start, size)


def verify_linked(original, linked, definitions, symbols):
    original_pe = pefile.PE(data=original)
    addresses = [definitions[name]['va'] for name in TABLES]
    slot = definitions['_g_raceHudAssetTable']['va']
    relocs = relocated_operands(original_pe)
    for sites in SELECTORS:
        for site, addr in zip(sites, addresses):
            if (original_pe.get_data(site, 10) != b'\xc7\x05' + struct.pack('<II', slot, addr) or
                    not {site+2, site+6} <= relocs):
                raise ValueError('Original HUD selector does not publish the rectangle table')
    expected = table_span(original_pe, addresses, relocs)
    if any(symbols[name]['owner'] != 'race.obj' or symbols[name]['function'] for name in TABLES):
        raise ValueError('Linked HUD rectangle table owner differs')
    linked_pe = pefile.PE(data=linked)
    placed = [symbols[name]['address'] for name in TABLES]
    if table_span(linked_pe, placed, relocated_operands(linked_pe)) != expected:
        raise ValueError('Complete linked HUD rectangle table contents differ')
    return dict(original_rva=addresses[0]-original_pe.OPTIONAL_HEADER.ImageBase,
                linked_rva=placed[0]-linked_pe.OPTIONAL_HEADER.ImageBase,
                verified_bytes=len(expected), tables=len(TABLES), original_selection_sites=6)
