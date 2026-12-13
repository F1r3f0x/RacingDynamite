"""Verify the race menu catalog and its LISA producer share one loader-zero cell."""
import pefile

from import_thunks import relocated_operands

CELL = '_g_lisaFreeObjectSlots'
CONSUMERS = (
    ('_Menu_AddItemGroup', 'menu.obj', (0x1cc1, 0x1dd0), (b'\x8b\x0d', b'\x8b\x0d')),
    ('_Lisa_InitSpatialGrid', 'lisa3d.obj', (0x46d0a, 0x46d1b), (b'\xa3', b'\x8b\x1d')),
)


def verify_linked(original, linked, symbols):
    source = pefile.PE(data=original)
    image = pefile.PE(data=linked)
    base = image.OPTIONAL_HEADER.ImageBase
    cell = symbols[CELL]
    rva = cell['address'] - base
    section = image.get_section_by_rva(rva)
    if (not section or section.Name.rstrip(b'\0') != b'.data' or not section.Characteristics & 0x80000000
            or rva - section.VirtualAddress < section.SizeOfRawData
            or rva + 4 > section.VirtualAddress + section.Misc_VirtualSize
            or cell['owner'] != 'windows_zero_fill.obj' or cell['function']
            or '_g_menuModelEntries' in symbols):
        raise ValueError('Incorrect LISA catalog storage')
    source_refs = {r for r in relocated_operands(source) if source.get_dword_at_rva(r) == 0x63c5c0}
    linked_refs = {r for r in relocated_operands(image) if image.get_dword_at_rva(r) == cell['address']}
    if source_refs != {r for _, _, refs, _ in CONSUMERS for r in refs} or len(linked_refs) != 4:
        raise ValueError('Incorrect shared catalog reference count')
    for name, owner, refs, opcodes in CONSUMERS:
        info = symbols[name]
        if info['owner'] != owner or not info['function']:
            raise ValueError('Incorrect catalog function owner')
        end = min(v['address'] for v in symbols.values() if v['function'] and v['address'] > info['address'])
        sites = sorted(r for r in linked_refs if info['address'] <= base + r < end)
        if len(sites) != len(refs):
            raise ValueError('Incorrect catalog reference owner')
        for old, new, opcode in zip(refs, sites, opcodes):
            if source.get_data(old - len(opcode), len(opcode)) != opcode or image.get_data(new - len(opcode), len(opcode)) != opcode:
                raise ValueError('Incorrect catalog load or store')
    return dict(original_cell_va=0x63c5c0, linked_cell_va=cell['address'], verified_operands=len(linked_refs))
