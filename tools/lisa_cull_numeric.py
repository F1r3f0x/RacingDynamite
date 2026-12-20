"""Authenticate the six packed camera-culling constants and their x87 consumers."""
import struct

import pefile
from import_thunks import relocated_operands


LABEL = '_g_lisaCullNumeric'
ORIGINAL = 0x47ae40
PAYLOAD = struct.pack('<4d2f', 0.01, 0.0017453292519943333, -256.0, 1000.0, 1000.0, 262144.0)
CONSUMERS = (('_Lisa_CollectOrthographicVisibleObjects', 0x48c30, 572, (0, 0)),
             ('_Lisa_CollectVisibleObjects', 0x48e70, 1531, (8, 0, 0)),
             ('_Lisa_CullObjects', 0x49470, 2557, (8, 0, 0, 16, 24, 16, 24, 24, 24, 36, 36, 36, 8, 8, 8)))


def object_operands(coff, name, expected):
    body, refs = coff.function(name)
    offsets = []
    for off, symbol, kind in refs:
        if symbol == LABEL:
            addend = struct.unpack_from('<I', body, off)[0]
            opcode = b'\xd8\x0d' if addend == 36 else b'\xdc\x0d'
            if kind != 6 or off < 2 or body[off-2:off] != opcode:
                raise ValueError('Culling FMUL precision or DIR32 operand differs')
            offsets.append((off, addend))
    if tuple(addend for _, addend in offsets) != expected:
        raise ValueError('Culling numeric operands differ for ' + name)
    return offsets


def verify_object(coff):
    symbols = [s for s in coff.symbols.values() if s['name'] == LABEL and s['section'] > 0]
    if len(symbols) != 1 or symbols[0]['storage'] != 2:
        raise ValueError('Missing canonical culling numeric definition')
    sym = symbols[0]
    sec = coff.sections[sym['section']-1]
    at = sym['value']
    if (sec['flags'] & 0xa00000a0 or sec['flags'] & 0x40000040 != 0x40000040 or
            sec['data'][at:at+len(PAYLOAD)] != PAYLOAD or
            any(at-3 <= off < at+len(PAYLOAD) for off, _, _ in sec['relocations'])):
        raise ValueError('Culling numeric definition differs from readonly numeric fields')
    for name, _, _, expected in CONSUMERS:
        object_operands(coff, name, expected)


def verify_linked(original, linked, symbols, coff):
    source, image = pefile.PE(data=original), pefile.PE(data=linked)
    base = image.OPTIONAL_HEADER.ImageBase
    storage = symbols[LABEL]
    if storage['function'] or storage['owner'] != 'lisa3d.obj':
        raise ValueError('Wrong culling numeric owner')
    sites, old_sites = relocated_operands(image), relocated_operands(source)
    for pe, va, relocations in ((source, ORIGINAL, old_sites), (image, storage['address'], sites)):
        at = va - pe.OPTIONAL_HEADER.ImageBase
        sec = pe.get_section_by_rva(at)
        if (sec is None or sec.Name.rstrip(b'\0') != b'.rdata' or sec.Characteristics != 0x40000040 or
                at + len(PAYLOAD) > sec.VirtualAddress + min(sec.SizeOfRawData, sec.Misc_VirtualSize) or
                any(at-3 <= x < at+len(PAYLOAD) for x in relocations) or pe.get_data(at, len(PAYLOAD)) != PAYLOAD):
            raise ValueError('Linked culling numeric span differs')
    for name, old_rva, size, expected in CONSUMERS:
        record = symbols[name]
        if not record['function'] or record['owner'] != 'lisa3d.obj':
            raise ValueError('Wrong culling numeric consumer')
        original_uses = [source.get_dword_at_rva(x)-ORIGINAL for x in sorted(old_sites)
                         if old_rva <= x < old_rva+size and ORIGINAL <= source.get_dword_at_rva(x) < ORIGINAL+len(PAYLOAD)]
        if tuple(original_uses) != expected:
            raise ValueError('Original culling numeric operand sequence differs')
        for off, addend in object_operands(coff, name, expected):
            site = record['address'] - base + off
            if site not in sites or image.get_dword_at_rva(site) != storage['address'] + addend:
                raise ValueError('Linked culling numeric operand differs')
    return dict(original_va=ORIGINAL, linked_va=storage['address'], verified_bytes=len(PAYLOAD),
                verified_operands=sum(len(row[3]) for row in CONSUMERS))
