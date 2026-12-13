"""Verify the five writable VGA register tables and the neighboring runtime data."""
import struct

import pefile


TAGS = b'IGN\0VEG\0SMO\0BUG\0MON\0BUS\0RED\0ENF\0VAC\0BAN\0COO\0'


def inspect(raw, names_rva):
    pe = pefile.PE(data=raw)
    matches = [(i, s) for i, s in enumerate(pe.sections, 1) if s.Name.rstrip(b'\0') == b'.data']
    if len(matches) != 1:
        raise ValueError('Expected a single writable .data section')
    index, data = matches[0]
    start = data.VirtualAddress
    payload = data.get_data()
    names_offset = names_rva - start
    if (data.Characteristics != 0xc0000040 or min(len(payload), data.Misc_VirtualSize) < 0x6ac or
            not 0x6ac <= names_offset <= min(len(payload), data.Misc_VirtualSize) - len(TAGS)):
        raise ValueError('VGA or driver data outside file-backed writable storage')
    if (payload[0x4c:0x50] != bytes(4) or payload[0x67c:0x680] != bytes(4) or
            payload[0x680:0x6ac] != TAGS):
        raise ValueError('Color pointer, alignment or driver tags differ')
    cursor = 0x50
    for count in (25, 25, 25, 25, 30):
        for i in range(count):
            port, register, value = struct.unpack_from('<III', payload, cursor)
            if ((i == 0 and (port, register) != (0x3c2, 0)) or
                    port not in (0x3c2, 0x3d4, 0x3c4, 0x3ce, 0x3c0) or max(register, value) > 255):
                raise ValueError('Unexpected VGA port, index or value')
            cursor += 12
        if payload[cursor:cursor+4] != bytes(4):
            raise ValueError('VGA table trailing DWORD differs')
        cursor += 4
    base = pe.OPTIONAL_HEADER.ImageBase + start
    expected = tuple(base + offset for offset in range(0x6a8, 0x67f, -4))
    if struct.unpack_from('<11I', payload, names_offset) != expected:
        raise ValueError('Default driver pointer targets differ')
    entries = [e for block in pe.DIRECTORY_ENTRY_BASERELOC for e in block.entries if e.type]
    if any(start+0x4c <= e.rva < start+0x6ac for e in entries):
        raise ValueError('Unexpected relocation inside register tables or driver tags')
    fixups = sorted((e.rva-names_rva, e.type) for e in entries if names_rva <= e.rva < names_rva+44)
    if fixups != [(off, 3) for off in range(0, 44, 4)]:
        raise ValueError('Default driver table HIGHLOW relocations differ')
    return index, base, payload[0x4c:0x6ac]


def verify_linked(original, linked, symbols):
    _, original_base, expected = inspect(original, 0x7e560)
    if original_base != 0x47c000:
        raise ValueError('Original writable data base differs')
    name = '_g_defaultDriverNames'
    if name not in symbols:
        raise ValueError('Missing default driver name table')
    image_base = pefile.PE(data=linked, fast_load=True).OPTIONAL_HEADER.ImageBase
    names_rva = symbols[name]['address'] - image_base
    index, base, actual = inspect(linked, names_rva)
    if actual != expected:
        raise ValueError('Linked writable register tables differ from original')
    for symbol, offset, owner in (
        ('_g_vgaRegisterTables', 0x50, 'color.obj'),
        ('_g_tableOfSquares', 0x67c, 'color.obj'),
        ('_g_menuExtraTextStorage', 0x680, 'menu.obj'),
        (name, image_base + names_rva - base, 'menu.obj'),
    ):
        if symbols.get(symbol) != dict(segment=index, offset=offset, address=base+offset,
                                       owner=owner, function=False):
            raise ValueError('Linked data symbol owner or placement differs: ' + symbol)
    return dict(original_rva=0x7c04c, linked_rva=base-image_base+0x4c, file_bytes=len(actual),
                register_tables=5, register_writes=130, driver_names=11, linked_names_rva=names_rva)
