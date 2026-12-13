"""Verify the menu's writable texture and shade file paths in the linked PE."""
import pefile

from import_thunks import relocated_operands

TEXTURES = 0x4921a8
SHADE_OFFSET = 8 * 50
SIZE = SHADE_OFFSET + 25
LOADERS = {
    '_Menu_LoadTexturePages': (0x40cd60, ((0x19, 0), (0x6f, SHADE_OFFSET))),
    '_Menu_LoadShadeTables': (0x40ce00, ((0x23, SHADE_OFFSET),)),
}


def path_bytes(pe, start, loaders):
    base = pe.OPTIONAL_HEADER.ImageBase
    rva = start - base
    section = pe.get_section_by_rva(rva)
    if (section is None or section.Name.rstrip(b'\0') != b'.data'
            or section.Characteristics != 0xc0000040
            or rva + SIZE > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData)):
        raise ValueError('Menu file paths require initialized writable data')
    expected = {
        loaders[name] - base + offset: start + addend
        for name, (_, operands) in LOADERS.items() for offset, addend in operands
    }
    actual = {}
    for site in relocated_operands(pe):
        if rva - 3 <= site < rva + SIZE:
            raise ValueError('Unexpected relocation inside the menu file paths')
        target = pe.get_dword_at_rva(site)
        if start <= target < start + SIZE:
            actual[site] = target
    if actual != expected:
        raise ValueError('Menu file path pointer sites differ')
    return pe.get_data(rva, SIZE)


def verify_linked(original, linked, symbols):
    source = pefile.PE(data=original)
    image = pefile.PE(data=linked)
    names = ('_g_menuTextureFilePaths', '_g_menuCanadaShadeFile', *LOADERS)
    for name in names:
        symbol = symbols[name]
        if symbol['owner'] != 'menu.obj' or symbol['function'] != (name in LOADERS):
            raise ValueError('Incorrect menu file path owner')
    start = symbols[names[0]]['address']
    if symbols[names[1]]['address'] != start + SHADE_OFFSET:
        raise ValueError('Menu shade path must follow the eight texture filenames')
    expected = path_bytes(source, TEXTURES, {n: va for n, (va, _) in LOADERS.items()})
    actual = path_bytes(image, start, {n: symbols[n]['address'] for n in LOADERS})
    if actual != expected:
        raise ValueError('Menu file path bytes differ')
    return {'verified_bytes': SIZE, 'texture_files': 8, 'pointer_sites': 3, 'linked_va': start}

# Original RVA, complete body length, local words, argument words, FPO flags.
RESOURCE_FRAMES = {
    '_Menu_LoadTexturePages': (0xcd60, 145, 0, 0, 0x1410),
    '_Menu_UpdateModelBufferSizeA': (0x101f0, 28, 0, 1, 0),
    '_Menu_UpdateModelBufferSizeB': (0x10210, 25, 0, 1, 0),
}


def verify_resource_frames(original, linked, symbols):
    from windows_debug import FPO, debug_overlay

    def records(raw, starts):
        rows = list(FPO.iter_unpack(debug_overlay(raw)[2]))
        for name, rva in starts.items():
            frame = RESOURCE_FRAMES[name]
            if [row[1:] for row in rows if row[0] == rva] != [frame[1:]]:
                raise ValueError('Unexpected menu resource frame for ' + name)

    records(original, {name: frame[0] for name, frame in RESOURCE_FRAMES.items()})
    base = pefile.PE(data=linked, fast_load=True).OPTIONAL_HEADER.ImageBase
    starts = {}
    for name in RESOURCE_FRAMES:
        symbol = symbols[name]
        if symbol['owner'] != 'menu.obj' or not symbol['function']:
            raise ValueError('Unexpected menu resource function owner for ' + name)
        starts[name] = symbol['address'] - base
    records(linked, starts)
    return {'frame_rvas': starts, 'functions': len(starts)}
