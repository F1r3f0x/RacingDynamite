"""Verify the writable MCI command buffers and their frame counters."""
from collections import Counter

import pefile

from import_thunks import relocated_operands
from race_localized_text import stored
from windows_debug import FPO, debug_overlay


START = 0x4ba7b0
SIZE = 160
FIELDS = {
    '_g_cdPlayEndFrame': 0, '_g_cdLastLengthRaw': 4,
    '_g_cdTrackPosCommandA': 8, '_g_cdSeekCommand': 48,
    '_g_cdTrackPosCommandB': 80, '_g_cdPlayCommand': 120,
}

# Each operand is relative to its complete original function. Its fixup must
# still address the same byte of the command block, including formatter slices.
READERS = {
    '_Audio_CheckCDMediaPresent': (0x57b50, (0x60, 0x71, 0x10b, 0x12a)),
    '_Audio_SeekCDFrame': (0x57d60, (5, 0x1f)),
    '_Audio_InitCDTracks': (0x57da0, (0x74, 0x8e)),
    '_Audio_PlayCDFrames': (0x57f60, (9, 0x13, 0x21, 0x26, 0x40)),
    '_Audio_ResumeCD': (0x57fe0, (0x1c,)),
}


C_READERS = {'_Audio_CheckCDMediaPresent', '_Audio_InitCDTracks'}


def references(image, start, readers, c_frames=None):
    base = image.OPTIONAL_HEADER.ImageBase
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type and start - 3 <= base + entry.rva < start + SIZE:
                raise ValueError('Relocation overlaps writable MCI command storage')
    sites = {rva for rva in relocated_operands(image)
             if start <= image.get_dword_at_rva(rva) < start + SIZE}
    observed = {}
    for name, (_, offsets) in READERS.items():
        if c_frames is not None and name in C_READERS:
            address = readers[name]
            size = c_frames.get(address, 0)
            section = image.get_section_by_rva(address)
            if (size <= 0 or section is None or section.Name.rstrip(b'\0') != b'.text' or
                    len(image.get_data(address, size)) != size):
                raise ValueError('MCI command reader requires a complete text extent: ' + name)
            inside = {site for site in sites if address <= site and site + 4 <= address + size}
            observed[name] = Counter(image.get_dword_at_rva(site) - start for site in inside)
            sites -= inside
            continue
        for offset in offsets:
            site = readers[name] + offset
            section = image.get_section_by_rva(site)
            if site not in sites or section is None or section.Name.rstrip(b'\0') != b'.text':
                raise ValueError('Missing MCI command reference in ' + name)
            sites.remove(site)
            prefix = image.get_data(site - 2, 2)
            if prefix[-1:] in (b'\x68', b'\xa3'):
                prefix = prefix[-1:]
            elif prefix not in (b'\x39\x05', b'\x8b\x0d'):
                raise ValueError('Unexpected MCI command instruction in ' + name)
            observed[name, offset] = prefix, image.get_dword_at_rva(site) - start
    if sites:
        raise ValueError('Unexpected MCI command reference')
    return observed


def verify_linked(original, linked, symbols):
    before, after = pefile.PE(data=original), pefile.PE(data=linked)

    def address(name, function):
        item = symbols.get(name)
        if not item or item['function'] != function or item['owner'] != ('audio.obj' if function else 'file_sound_storage.obj'):
            raise ValueError('Incorrect MCI command owner for ' + name)
        return item['address']

    first = address('_g_cdPlayEndFrame', False)
    if any(address(name, False) != first + offset for name, offset in FIELDS.items()):
        raise ValueError('Incorrect MCI command buffer order or alignment')
    if stored(after, first, SIZE, b'.data') != stored(before, START, SIZE, b'.data'):
        raise ValueError('MCI command text, counters or zero cells differ')
    native = {name: rva for name, (rva, _) in READERS.items()}
    rebuilt = {name: address(name, True) - after.OPTIONAL_HEADER.ImageBase for name in READERS}
    expected = references(before, START, native)
    fixed = {site: operand for site, operand in expected.items() if site[0] not in C_READERS}
    for name in C_READERS:
        fixed[name] = Counter(operand[1] for site, operand in expected.items() if site[0] == name)
    frames = {rva: size for rva, size, _, _, _ in FPO.iter_unpack(debug_overlay(linked)[2])}
    if references(after, first, rebuilt, frames) != fixed:
        raise ValueError('MCI command instruction or field offset differs')
    return dict(original_va=START, linked_va=first, initialized_bytes=SIZE,
                fields=len(FIELDS), readers=len(READERS), references=len(expected))
