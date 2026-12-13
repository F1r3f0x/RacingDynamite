"""Verify the menu defaults and six interleaved locale records in production .data."""
import struct

import pefile

from import_thunks import relocated_operands
from menu_configuration_layout import RESOURCE_MAPS
from race_localized_text import stored

START, END = 0x47e58c, 0x491020
CONFIG, ITEMS, ROUTES = 0x47eae0, 0x490788, 0x4909e0
OBJECTS = (
    ('_g_menuDefaultRecords', 0x47e590),
    ('_g_menuNotificationTimeouts', 0x47e8d8),
    ('_g_menuLookupFilename', 0x47e928),
    ('_g_menuSettingsText', 0x47e940),
    ('_g_menuSpriteFilenames', 0x47e9c8),
    ('_g_menuGhostFilenames', 0x47ea50),
    ('_g_menuConfigurationData', CONFIG),
    ('_g_menuResourceLocalizedItems', ITEMS),
    ('_g_menuResourceRoutes', ROUTES),
)


def image_span(pe):
    section, = (s for s in pe.sections if s.Name.rstrip(b'\0') == b'.data')
    rva = section.VirtualAddress + 0x258c
    address = pe.OPTIONAL_HEADER.ImageBase + rva
    data = stored(pe, address, END - START, b'.data')
    sites = []
    for block in pe.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            offset = entry.rva - rva
            if entry.type and 0 <= offset < len(data):
                if entry.type != 3:
                    raise ValueError('Unexpected menu configuration relocation type')
                sites.append(offset)
    return address, data, sorted(sites)


def verify_linked(original, linked, symbols, menu, definitions, functions):
    source, candidate = pefile.PE(data=original), pefile.PE(data=linked)
    old, expected, sites = image_span(source)
    base, actual, linked_sites = image_span(candidate)
    if old != START or len(sites) != 3473 or sites != linked_sites:
        raise ValueError('Menu configuration relocation positions differ')
    for name, address in OBJECTS:
        sym = symbols[name]
        if sym['function'] or sym['owner'] != 'menu.obj' or sym['address'] != base + address - START:
            raise ValueError('Menu configuration object placement differs: ' + name)

    coff_symbols = {sym['name']: sym for sym in menu.symbols.values()}
    references = {}
    for (name, address), end in zip(OBJECTS[-3:], (ITEMS, ROUTES, END)):
        sym = coff_symbols[name]
        section = menu.sections[sym['section'] - 1]
        for field, target, kind in section['relocations']:
            offset = field - sym['value']
            if 0 <= offset < end - address:
                site = address - START + offset
                if kind != 6 or site in references:
                    raise ValueError('Unexpected COFF menu pointer')
                references[site] = target, struct.unpack_from('<I', section['data'], field)[0]
    if sorted(references) != sites:
        raise ValueError('Compiled menu pointer fields differ from original relocations')

    cursor = 0
    for site in sites:
        if site < cursor or expected[cursor:site] != actual[cursor:site]:
            raise ValueError('Menu configuration bytes differ before ' + hex(START + site))
        name, addend = references[site]
        if name in definitions:
            target = definitions[name]['va'] + addend
        elif name in functions:
            target = functions[name] + addend
        else:
            target, = (va + addend - offset for va, length, label, offset in RESOURCE_MAPS
                       if '_' + label == name and offset <= addend < offset + length)
        if (struct.unpack_from('<I', expected, site)[0] != target or
                struct.unpack_from('<I', actual, site)[0] != symbols[name]['address'] + addend):
            raise ValueError('Menu configuration pointer differs at ' + hex(START + site))
        cursor = site + 4
    if expected[cursor:] != actual[cursor:]:
        raise ValueError('Menu configuration trailing bytes differ')
    initializer = '_Menu_InitConfiguration'
    body, _ = menu.function(initializer)
    accesses = []
    for image, rva, size, config in (
            (source, 0x4a60, 19362, CONFIG),
            (candidate, symbols[initializer]['address'] - candidate.OPTIONAL_HEADER.ImageBase,
             len(body), symbols['_g_menuConfigurationData']['address'])):
        fields = []
        for operand in sorted(relocated_operands(image)):
            if rva <= operand < rva + size:
                value = image.get_dword_at_rva(operand)
                if config <= value < config + ITEMS - CONFIG:
                    fields.append(value - config)
        accesses.append(fields)
    if len(accesses[0]) != 2265 or accesses[0] != accesses[1]:
        raise ValueError('Menu initializer field operands differ')
    return dict(initializer_operands=len(accesses[0]), original_va=START, linked_va=base, verified_bytes=END-START, verified_pointers=len(sites))
