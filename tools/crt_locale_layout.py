"""Verify the six writable CRT locale handles, the code page and their callers."""
from import_thunks import relocated_operands

SIZE = 7 * 4


def references(image, start):
    rva = start - image.OPTIONAL_HEADER.ImageBase
    section = image.get_section_by_rva(rva)
    if (section is None or section.Name.rstrip(b'\0') != b'.data' or
            section.Characteristics != 0xc0000040 or
            rva + SIZE > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize) or
            image.get_data(rva, SIZE) != bytes(SIZE)):
        raise ValueError('Expected seven initialized zero DWORDs in writable CRT locale data')
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        if any(entry.type and rva - 3 <= entry.rva < rva + SIZE for entry in block.entries):
            raise ValueError('Unexpected relocation inside CRT locale storage')
    uses = {}
    for site in relocated_operands(image):
        target = image.get_dword_at_rva(site)
        if start <= target < start + SIZE:
            uses[site] = target - start
    return uses


CHARACTER_FIELDS = (('_g_crtCharacterClass', 0), ('_g_crtWideCharacterClass', 4),
                    ('_g_crtCharacterTypes', 8), ('_g_crtMultibyteMax', 524),
                    ('_g_crtDecimalPoint', 528))


def character_data(image, rva):
    size = 529
    section = image.get_section_by_rva(rva)
    if (section is None or section.Name.rstrip(b'\0') != b'.data' or
            section.Characteristics != 0xc0000040 or
            rva + size > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize)):
        raise ValueError('CRT character table requires writable initialized data')
    relocs = [(entry.rva - rva, entry.type) for block in image.DIRECTORY_ENTRY_BASERELOC
              for entry in block.entries if entry.type and rva - 3 <= entry.rva < rva + size]
    if sorted(relocs) != [(0, 3), (4, 3)]:
        raise ValueError('Incorrect CRT character table pointer relocations')
    # Both pointers skip the leading 16-bit EOF classification.
    target = image.OPTIONAL_HEADER.ImageBase + rva + 10
    if any(image.get_dword_at_rva(rva + i) != target for i in (0, 4)):
        raise ValueError('Incorrect initial CRT character table pointer')
    return image.get_data(rva + 8, size - 8)
