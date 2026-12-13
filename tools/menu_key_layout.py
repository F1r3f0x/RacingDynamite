"""Verify the writable menu key maps, dispatch tables, credits and driver names."""
import struct
import pefile

from import_thunks import relocated_operands
from menu_configuration_layout import RESOURCE_MAPS

START = 0x47dc70
END = 0x47e58c
PARTS = (
    ('_g_menuResourceKeyRestore', START),
    ('_g_menuResourceKeys', 0x47dd70),
    ('_g_menuResourceAcceptedKeys', 0x47de70),
    ('_g_menuResourceCallbacks', 0x47df70),
    ('_g_menuCheatStrings', 0x47df88),
    ('_g_menuResourceTrackNames', 0x47dfa8),
    ('_g_menuTrackPixelOffsets', 0x47dfc8),
    ('_g_menuTextResources', 0x47dfe8),
    ('_g_defaultDriverNames', 0x47e560),
)
CALLBACKS = (
    ('_Menu_SetViewDistanceA', 0x4045b0),
    ('_Menu_SetViewDistanceB', 0x4045e0),
    ('_Menu_ToggleScreenModeCallback', 0x404610),
    ('_Menu_RestoreSettingsCallback', 0x404740),
    ('_Menu_ResetGhostsCallback', 0x404790),
)


def verify_tables(src, img, symbols, original_sites, linked_sites):
    old_base, base = src.OPTIONAL_HEADER.ImageBase, img.OPTIONAL_HEADER.ImageBase
    start = symbols[PARTS[0][0]]['address']
    data = img.get_section_by_rva(start - base)
    if (not data or data.Name.rstrip(b'\0') != b'.data' or data.Characteristics != 0xc0000040 or
            start - base - data.VirtualAddress != 0x1c70 or
            0x1c70 + END - START > min(data.SizeOfRawData, data.Misc_VirtualSize)):
        raise ValueError('Incorrect menu key and credits placement')
    delta = start - START
    for name, va in PARTS:
        item = symbols[name]
        if item['owner'] != 'menu.obj' or item['function'] or item['address'] != va + delta:
            raise ValueError('Incorrect menu table placement: ' + name)
    expected = bytearray(src.get_data(START - old_base, END - START))
    outgoing = {r + old_base for r in original_sites if START <= r + old_base < END}
    actual = {r + base - delta for r in linked_sites if start <= r + base < END + delta}
    if len(outgoing) != 348 or actual != outgoing:
        raise ValueError('Menu table relocations differ')
    for va in outgoing:
        target = src.get_dword_at_rva(va - old_base)
        if 0x47df70 <= va < 0x47df84:
            name, entry = CALLBACKS[(va - 0x47df70) // 4]
            item = symbols[name]
            if target != entry or item['owner'] != 'menu.obj' or not item['function']:
                raise ValueError('Incorrect menu callback target')
            resolved = item['address']
        else:
            if not 0x47c680 <= target < 0x47dc30:
                raise ValueError('Menu text target outside original writable pool')
            resolved = target + delta
        struct.pack_into('<I', expected, va - START, resolved)
    if img.get_data(start - base, END - START) != expected:
        raise ValueError('Menu key maps, credits, tables or their targets differ')
    return delta, len(outgoing)


def verify_linked(original, linked, symbols):
    src, img = pefile.PE(data=original), pefile.PE(data=linked)
    old_base, base = src.OPTIONAL_HEADER.ImageBase, img.OPTIONAL_HEADER.ImageBase
    original_sites, linked_sites = relocated_operands(src), relocated_operands(img)
    delta, count = verify_tables(src, img, symbols, original_sites, linked_sites)
    pages = symbols['_g_menuConfigurationData']
    if pages['owner'] != 'menu.obj' or pages['function']:
        raise ValueError('Incorrect menu page data owner')
    records = [(va, length, offset) for va, length, name, offset in RESOURCE_MAPS if name == 'g_menuResourcePages']
    expected_slots = {}
    for r in original_sites:
        target = src.get_dword_at_rva(r)
        if not START <= target < END or src.get_section_by_rva(r).Characteristics & 0x20000000:
            continue
        va = r + old_base
        offsets = [offset + va - first for first, length, offset in records if first <= va and va + 4 <= first + length]
        if len(offsets) != 1:
            raise ValueError('Unidentified menu page key slot')
        expected_slots[pages['address'] - base + va - 0x47eae0] = target + delta
    if len(expected_slots) != 145:
        raise ValueError('Incorrect original menu page key slot count')
    for r, target in expected_slots.items():
        if r not in linked_sites or img.get_dword_at_rva(r) != target:
            raise ValueError('Menu page key pointer differs')
    return dict(verified_bytes=END - START, table_relocations=count, page_key_pointers=len(expected_slots))
