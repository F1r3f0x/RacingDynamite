"""Verify the file-backed menu and file globals following the CRT pointer tables."""
import pefile


def inspect(raw):
    image = pefile.PE(data=raw)
    sections = [(i, s) for i, s in enumerate(image.sections, 1) if s.Name.rstrip(b'\0') == b'.data']
    if len(sections) != 1:
        raise ValueError('Expected one writable data section')
    index, section = sections[0]
    expected = bytes(8) + b'MenuBkg.dat\0rb\0' + bytes(9)
    if (section.Characteristics != 0xc0000040 or section.Misc_VirtualSize < 0x4c or
            section.get_data()[0x2c:0x4c] != expected):
        raise ValueError('Menu data prefix bytes or placement differ')
    start = section.VirtualAddress
    if any(start + 0x2c <= e.rva < start + 0x4c and e.type
           for block in image.DIRECTORY_ENTRY_BASERELOC for e in block.entries):
        raise ValueError('Unexpected relocation inside menu data prefix')
    return index, start, image.OPTIONAL_HEADER.ImageBase + start


def verify_linked(original, linked, symbols):
    _, original_rva, original_base = inspect(original)
    if original_base != 0x47c000:
        raise ValueError('Original menu writable data address differs')
    section, linked_rva, base = inspect(linked)
    for name, owner, offset in (
        ('_g_menuBackgroundStorage', 'menu.obj', 0x30),
        ('_g_fileReadMode', 'file.obj', 0x40),
        ('_g_menuGroups', 'menu.obj', 0x44),
        ('_g_menuGroupCount', 'menu.obj', 0x48),
    ):
        if symbols.get(name) != dict(segment=section, offset=offset, address=base + offset,
                                     owner=owner, function=False):
            raise ValueError('Menu data prefix owner or address differs: ' + name)
    return dict(original_rva=original_rva + 0x2c, linked_rva=linked_rva + 0x2c, file_bytes=32)
