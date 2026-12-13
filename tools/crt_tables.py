"""Verify the ordered Windows CRT constructor and termination slots."""
import struct

import pefile

# Ordered slots in the complete original44-byte writable prefix.
SLOTS = (None, 'Menu_InitModelDataThunk', None, None, 'Crt_InitStreamTable',
         None, None, 'Crt_TerminateStreams', None, None, None)
ORIGINAL_TARGETS = {'Menu_InitModelDataThunk': 0x402970, 'Crt_InitStreamTable': 0x46a6a0,
                    'Crt_TerminateStreams': 0x46a770}


def check_prefix(raw, targets):
    image = pefile.PE(data=raw)
    sections = [s for s in image.sections if s.Name.rstrip(b'\0') == b'.data']
    if len(sections) != 1 or any(s.Name.rstrip(b'\0') == b'.CRT' for s in image.sections):
        raise ValueError('CRT tables must reside in the single .data section')
    section = sections[0]
    size = 4 * len(SLOTS)
    expected = b''.join(struct.pack('<I', targets[target] if target else 0) for target in SLOTS)
    if (section.Characteristics != 0xc0000040 or section.Misc_VirtualSize < size or
            section.get_data()[:size] != expected):
        raise ValueError('CRT table contents or writable placement differ')
    start = section.VirtualAddress
    relocations = sorted((e.rva - start, e.type) for block in image.DIRECTORY_ENTRY_BASERELOC
                         for e in block.entries if e.type and start <= e.rva < start + size)
    if relocations != [(4*i, 3) for i, target in enumerate(SLOTS) if target]:
        raise ValueError('CRT table base relocations differ')
    return start
