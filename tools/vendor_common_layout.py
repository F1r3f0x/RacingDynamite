"""Original relative placement of nine uninitialized default LIBC allocations."""
from collections import Counter
import struct

import pefile

from import_thunks import relocated_operands


START = 0x64ae60
SIZE = 4384
FIELDS = (
    ('___pioinfo', 0, 256), ('__nhandle', 0x100, 4), ('__crtheap', 0x104, 4),
    ('___piob', 0x108, 4), ('__bufin', 0x110, 4096), ('__nstream', 0x1110, 4),
    ('__acmdln', 0x1114, 4), ('___onexitend', 0x1118, 4), ('___onexitbegin', 0x111c, 4),
)
READERS = {
    '__ioinit': (0x6ef10, 'LIBC:ioinit.obj', ((0x2c, 0), (0x32, 0x100), (0xa7, 4))),
    '_free': (0x693b0, 'LIBC:free.obj', ((0x3d, 0x104),)),
    '__fcloseall': (0x6fb50, 'LIBC:closeall.obj', ((0xd, 0x1110), (0x1e, 0x108))),
    '__setargv': (0x6e620, 'LIBC:stdargv.obj', ((0x19, 0x1114), (0x2a, 0x1114))),
}
FONT_ENDS = {
    '_Font_InitSystem': (0x56180, 0x5a), '_Font_Shutdown': (0x56210, 0x45),
    '_Font_Parse': (0x56270, 0x73),
}
RUNTIME_REFERENCES = {0: 31, 4: 1, 0x100: 22, 0x104: 11, 0x108: 11,
                      0x110: 2, 0x1110: 12, 0x1114: 5, 0x1118: 1, 0x111c: 3}


def order_suffix():
    # LINK 4.20 adds one underscore to C identifiers in the order file.
    return ''.join(name[1:] + '\n' for name, _, _ in FIELDS).encode('ascii')


def verify_lane(image, first, fonts, readers, font_readers, exit_va, iob):
    base = image.OPTIONAL_HEADER.ImageBase
    start = first - base
    section = image.get_section_by_rva(start)
    if (section is None or section.Name.rstrip(b'\0') != b'.data' or
            section.Characteristics != 0xc0000040 or start < section.VirtualAddress + section.SizeOfRawData or
            start + SIZE > section.VirtualAddress + section.Misc_VirtualSize):
        raise ValueError('Default runtime commons are outside writable loader-zero storage')
    fixes = relocated_operands(image)
    if any(start - 3 <= rva < start + SIZE for rva in fixes):
        raise ValueError('Base relocation overlaps uninitialized runtime storage')

    def field(site, address):
        if site not in fixes or image.get_dword_at_rva(site) != address:
            raise ValueError('Incorrect runtime or font address at RVA ' + hex(site))

    for name, (_, _, fields) in READERS.items():
        for offset, target in fields:
            field(readers[name] - base + offset, first + target)
    # The CRT's private doexit is reached by a direct call in the public exit wrapper.
    call = exit_va - base + 9
    if image.get_data(call, 1) != b'\xe8':
        raise ValueError('Runtime exit wrapper call differs')
    doexit = call + 5 + struct.unpack('<i', image.get_data(call + 1, 4))[0]
    for offset, target in ((0x3b, 0x111c), (0x44, 0x1118), (0x4d, 0x111c), (0x60, 0x111c)):
        field(doexit + offset, first + target)
    field(iob - base, first + 0x110)
    field(iob - base + 8, first + 0x110)

    # Native font loop bounds happen to equal the address of the first CRT common.
    # Test the real array extent independently, including builds where the addresses differ.
    font_sites = {font_readers[n] - base + off for n, (_, off) in FONT_ENDS.items()}
    for site in font_sites:
        field(site, fonts + 48000)
    incoming = Counter()
    for site in fixes - font_sites:
        value = image.get_dword_at_rva(site)
        if first <= value < first + SIZE:
            incoming[value - first] += 1
    if incoming != RUNTIME_REFERENCES:
        raise ValueError('Default runtime common reference inventory differs')
    return first - (fonts + 48000)


def verify_zero_domain(image, region, tail, fonts, first):
    # The original numeric domain spans the file-backed zeros and the loader
    # zeros. The nine real runtime commons supply its final allocation.
    prefix_size = 160
    domain_size = 1634848
    if tail != region + prefix_size or first != fonts + 48000 or first + SIZE != region + domain_size:
        raise ValueError('Game and runtime zero-domain boundaries differ')
    start = region - image.OPTIONAL_HEADER.ImageBase
    end = start + domain_size
    section = image.get_section_by_rva(start)
    if (section is None or section.Name.rstrip(b'\0') != b'.data' or
            section.Characteristics != 0xc0000040 or end > section.VirtualAddress + section.Misc_VirtualSize):
        raise ValueError('Zero domain exceeds writable data')
    raw_end = section.VirtualAddress + section.SizeOfRawData
    count = min(end, raw_end) - start
    if count < prefix_size:
        raise ValueError('File-backed zero prefix is incomplete')
    stored = image.get_data(start, count)
    if len(stored) != count or any(stored):
        raise ValueError('Nonzero or missing storage in the shared domain')
    if any(start - 3 <= site < end for site in relocated_operands(image)):
        raise ValueError('Base relocation overlaps the shared zero domain')
    return dict(total_bytes=domain_size, file_backed_bytes=count,
                loader_zero_bytes=domain_size-count, game_bytes=domain_size-SIZE, runtime_bytes=SIZE)


def verify_linked(original, linked, symbols):
    before, after = pefile.PE(data=original), pefile.PE(data=linked)
    def address(name, owner, function):
        item = symbols.get(name)
        if not item or item['owner'] != owner or item['function'] != function:
            raise ValueError('Incorrect runtime layout owner for ' + name)
        return item['address']

    first = address('___pioinfo', '<common>', False)
    if {n for n, item in symbols.items() if item['owner'] == '<common>'} != {n for n, _, _ in FIELDS}:
        raise ValueError('Unexpected production common allocation')
    for name, offset, _ in FIELDS:
        if address(name, '<common>', False) != first + offset:
            raise ValueError('Incorrect default runtime common order for ' + name)
    base = before.OPTIONAL_HEADER.ImageBase
    old_gap = verify_lane(before, START, 0x63f2e0, {n: base+r for n,(r,_,_) in READERS.items()},
                          {n: base+r for n,(r,_) in FONT_ENDS.items()}, 0x4697e0, 0x4bb170)
    if old_gap:
        raise ValueError('Original font end and first runtime common differ')
    new_gap = verify_lane(after, first, address('_g_fonts', 'windows_zero_fill.obj', False),
                          {n: address(n, owner, True) for n, (_, owner, _) in READERS.items()},
                          {n: address(n, 'font.obj', True) for n in FONT_ENDS},
                          address('_exit', 'LIBC:crt0dat.obj', True), address('__iob', 'LIBC:_file.obj', False))
    original_domain = verify_zero_domain(before, base + 0xbcd60, base + 0xbce00, 0x63f2e0, START)
    linked_domain = verify_zero_domain(after, address('_Ignition_ZeroFillRegion', 'windows_zero_fill.obj', False),
                                       address('_Ignition_ZeroFillTail', 'windows_zero_fill.obj', False),
                                       address('_g_fonts', 'windows_zero_fill.obj', False), first)
    return dict(original_va=START, linked_va=first, original_domain=original_domain,
                linked_domain=linked_domain, extent=SIZE, common_bytes=sum(n for _, _, n in FIELDS),
                fields=len(FIELDS), runtime_references=sum(RUNTIME_REFERENCES.values()),
                font_end_references=len(FONT_ENDS), linked_distance_from_font_end=new_gap)
