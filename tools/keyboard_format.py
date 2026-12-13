"""Place the complete VC4.2 DirectInput keyboard data contribution in RX .text."""
import struct

import pefile

from import_thunks import relocated_operands
from matching_core import Coff

OBJECTS = '_g_nativeKeyboardObjects'
FORMAT = '_g_nativeKeyboardFormat'
GUID = '_g_nativeKeyGuid'
BEFORE = '_GetDeviceCaps@8'
AFTER = '_DirectInputCreateA@16'
TABLE_SIZE = 256 * 16
SIZE = TABLE_SIZE + 24


def payload(guid, table):
    entries = (struct.pack('<4I', guid, key, 0x8000000c | key << 8, 0)
               for key in range(256))
    return b''.join(entries) + struct.pack('<6I', 24, 16, 2, 256, 256, table)


def orderable_object(source, destination):
    raw = bytearray(source.read_bytes())
    coff = Coff(raw)
    [(idx, definition)] = [(i, s) for i, s in coff.symbols.items() if s['name'] == '.kbdf']
    number = definition['section']
    header = 20 + 40 * (number - 1)
    section = coff.sections[number - 1]
    names = [(s['name'], s['value']) for s in coff.symbols.values()
             if s['section'] == number and s['storage'] == 2]
    relocations = [(i, GUID, 6) for i in range(0, TABLE_SIZE, 16)] + [(SIZE - 4, OBJECTS, 6)]
    # LINK 4.2 uses the external immediately following the section auxiliary
    # record as the order key. Here it names the descriptor inside the block.
    if (number <= 0 or raw[header:header+8] != b'.kbdf\0\0\0' or
            section['flags'] != 0xc0400040 or section['data'] != payload(0, 0) or
            section['relocations'] != relocations or len(definition['aux']) != 18 or
            definition['aux'][14] != 0 or names != [(FORMAT, TABLE_SIZE), (OBJECTS, 0)] or
            coff.symbols[idx+2]['name'] != FORMAT):
        raise ValueError('Unexpected compiler keyboard contribution or order key')
    symtab = struct.unpack_from('<I', raw, 8)[0]
    symbol = symtab + idx * 18
    raw[header:header+8] = raw[symbol:symbol+8] = b'.text\0\0\0'
    struct.pack_into('<I', raw, header+36, 0x60401020)  # RX code COMDAT, 8-byte aligned
    raw[symbol+18+14] = 1  # IMAGE_COMDAT_SELECT_NODUPLICATES
    destination.write_bytes(raw)


def verify_image(raw, addresses):
    pe = pefile.PE(data=raw)
    va = addresses[OBJECTS]
    rva = va - pe.OPTIONAL_HEADER.ImageBase
    section = pe.get_section_by_rva(rva)
    if (section is None or section.Name.rstrip(b'\0') != b'.text' or
            section.Characteristics != 0x60000020 or addresses[BEFORE] + 10 != va or
            addresses[FORMAT] != va + TABLE_SIZE or addresses[AFTER] != va + SIZE or
            pe.get_data(rva-4, 4) != b'\xcc'*4 or
            pe.get_data(rva, SIZE) != payload(addresses[GUID], va)):
        raise ValueError('Keyboard data, alignment or adjacent import thunk differs')
    offsets = {p-rva for p in relocated_operands(pe) if rva <= p < rva+SIZE}
    if offsets != set(range(0, TABLE_SIZE, 16)) | {SIZE-4}:
        raise ValueError('Keyboard HIGHLOW relocation coverage differs')
    return rva


def order_region(original, definitions):
    addresses = {name: definitions[name]['va'] for name in (GUID, OBJECTS, FORMAT, BEFORE, AFTER)}
    rva = verify_image(original, addresses)
    return dict(symbol=FORMAT, rva=rva, byte_size=SIZE)


def verify_linked(raw, symbols):
    if any(symbols[n]['owner'] != 'input.obj' or symbols[n]['function'] for n in (OBJECTS, FORMAT, GUID)):
        raise ValueError('Linked keyboard data owner differs')
    rva = verify_image(raw, {n: symbols[n]['address'] for n in (GUID, OBJECTS, FORMAT, BEFORE, AFTER)})
    return dict(linked_rva=rva, verified_bytes=SIZE, highlow_relocations=257)
