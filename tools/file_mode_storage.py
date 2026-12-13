"""Verify the writable file version and both fopen mode strings."""
import pefile

from import_thunks import relocated_operands
from race_localized_text import stored


START = 0x4ba788
SIZE = 20
FIELDS = {'_g_fileVersion': 0, '_g_fileTextReadMode': 12, '_g_fileUpdateMode': 16}
# Full original routine RVA, immediate operand offset, and destination field.
READERS = {
    '_File_GetSize': (0x57630, 7, '_g_fileTextReadMode'),
    '_File_CheckReadable': (0x576b0, 5, '_g_fileTextReadMode'),
    '_File_OpenInSearchPaths': (0x576e0, 155, '_g_fileUpdateMode'),
}


def check_references(image, start, readers):
    base = image.OPTIONAL_HEADER.ImageBase
    fixups = relocated_operands(image)
    observed = {site for site in fixups if start <= image.get_dword_at_rva(site) < start + SIZE}
    expected = set()
    for name, (_, offset, field) in READERS.items():
        site = readers[name] + offset
        section = image.get_section_by_rva(site)
        if (section is None or section.Name.rstrip(b'\0') != b'.text' or
                image.get_data(site - 1, 1) != b'\x68' or
                image.get_dword_at_rva(site) != start + FIELDS[field]):
            raise ValueError('Incorrect file mode PUSH in ' + name)
        expected.add(site)
    if observed != expected:
        raise ValueError('File mode reference inventory differs')
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type and start - 3 <= base + entry.rva < start + SIZE:
                raise ValueError('Relocation overlaps the file version or modes')


def verify_linked(original, linked, symbols):
    before = pefile.PE(data=original)
    after = pefile.PE(data=linked)

    def address(name, function):
        item = symbols.get(name)
        if not item or item['owner'] != ('file.obj' if function else 'file_sound_storage.obj') or item['function'] != function:
            raise ValueError('Incorrect file library owner for ' + name)
        return item['address']

    first = address('_g_fileVersion', False)
    if any(address(name, False) != first + offset for name, offset in FIELDS.items()):
        raise ValueError('File library version and mode order differs')
    if stored(before, START, SIZE, b'.data') != stored(after, first, SIZE, b'.data'):
        raise ValueError('File version, mode strings or alignment bytes differ')
    check_references(before, START, {name: rva for name, (rva, _, _) in READERS.items()})
    check_references(after, first, {name: address(name, True) - after.OPTIONAL_HEADER.ImageBase
                                    for name in READERS})
    return dict(original_va=START, linked_va=first, initialized_bytes=SIZE,
                readers=len(READERS), references=len(READERS))
