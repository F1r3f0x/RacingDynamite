"""Check the writable startup names, pointer tables and two shared flag cells."""
import struct

import pefile

from import_thunks import relocated_operands

START = 0x47dad9
TABLE = 0x47dc30
END = 0x47dc70
GROUPS = (
    ('_g_menuStartupTables', TABLE, 32, 6),
    ('_g_menuCheatStrings', 0x47df88, 0, 7),
    ('_g_menuResourceTrackNames', 0x47dfa8, 0, 8),
)


def verify_linked(original, linked, symbols):
    source = pefile.PE(data=original)
    image = pefile.PE(data=linked)
    old_base = source.OPTIONAL_HEADER.ImageBase
    base = image.OPTIONAL_HEADER.ImageBase
    table = symbols['_g_menuStartupTables']['address']
    delta = table - TABLE
    data = image.get_section_by_rva(table - base)
    if (not data or data.Name.rstrip(b'\0') != b'.data' or data.Characteristics != 0xc0000040
            or table - base - data.VirtualAddress != 0x1c30
            or table - symbols['_g_menuExtraTextStorage']['address'] != TABLE - 0x47c680
            or END + delta - base - data.VirtualAddress > min(data.SizeOfRawData, data.Misc_VirtualSize)):
        raise ValueError('Incorrect menu startup placement')
    expected = bytearray(source.get_data(START - old_base, END - START))
    targets = {}
    original_sites = set()
    for symbol, va, offset, count in GROUPS:
        info = symbols[symbol]
        rva = info['address'] - base
        if (info['owner'] != 'menu.obj' or info['function'] or
                image.get_section_by_rva(rva) != data or
                rva + offset + count * 4 - data.VirtualAddress > min(data.SizeOfRawData, data.Misc_VirtualSize)):
            raise ValueError('Incorrect writable menu pointer table')
        for index in range(count):
            position = offset + index * 4
            site = va + position
            target = source.get_dword_at_rva(site - old_base)
            if not START <= target < TABLE:
                raise ValueError('Original startup name target outside pool')
            original_sites.add(site - old_base)
            targets[rva + position] = target + delta
            if va == TABLE:
                struct.pack_into('<I', expected, site - START, target + delta)
    for pe, sites, start, end in ((source, original_sites, START, TABLE),
                                  (image, set(targets), START + delta, table)):
        actual = {r for r in relocated_operands(pe) if start <= pe.get_dword_at_rva(r) < end}
        if len(sites) != 21 or actual != sites:
            raise ValueError('Menu startup name relocation sites differ')
    if any(image.get_dword_at_rva(r) != target for r, target in targets.items()):
        raise ValueError('Menu startup name pointer targets differ')
    if image.get_data(START + delta - base, END - START) != expected:
        raise ValueError('Menu startup data bytes differ')
    relocs = relocated_operands(image)
    inside = {r for r in relocs if START + delta - base <= r < END + delta - base}
    if inside != {table - base + 32 + 4 * i for i in range(6)}:
        raise ValueError('Unexpected relocation inside menu startup data')
    for name, offset, original_refs in (
        ('_Menu_Tick', 24, (0x354d, 0x355f)),
        ('_Menu_InitAudio', 28, (0x3bf9, 0x3cda)),
    ):
        info = symbols[name]
        if info['owner'] != 'menu.obj' or not info['function']:
            raise ValueError('Incorrect menu startup flag consumer')
        body_start = info['address'] - base
        # Bound the scan to the actual function via the next linked code symbol.
        next_code = min(v['address'] - base for v in symbols.values()
                        if v['function'] and v['address'] > info['address'])
        consumers = sorted(r for r in relocs if body_start <= r < next_code and
                           image.get_dword_at_rva(r) == table + offset)
        if len(consumers) != 2:
            raise ValueError('Incorrect shared menu startup flag operands')
        load_opcode = 1 if name == '_Menu_Tick' else 2
        old_load, old_store = original_refs
        load, store = consumers
        if (image.get_data(load - load_opcode, load_opcode) != source.get_data(old_load - load_opcode, load_opcode)
                or image.get_data(store - 2, 2) != source.get_data(old_store - 2, 2)
                or image.get_data(store + 4, 4) != source.get_data(old_store + 4, 4)
                or any(source.get_dword_at_rva(r) != TABLE + offset for r in original_refs)):
            raise ValueError('Incorrect shared menu startup flag operands')
    return dict(verified_bytes=END - START, name_pointers=len(targets), shared_flag_operands=4,
                original_table_va=TABLE, linked_table_va=table)
