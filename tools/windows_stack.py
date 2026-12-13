"""Compile and verify the original file-backed STACK data section."""
import json

import pefile

from matching_build import build as compile_sources
from matching_core import Coff, sha
from windows_tracking import inside

SOURCE = 'decomp/metadata/windows_stack.c'
SECTION = b'STACK\0\0\0'
SIZE = 512


def section_rva(image_bytes):
    image = pefile.PE(data=image_bytes)
    matches = [section for section in image.sections if section.Name == SECTION]
    if len(matches) != 1:
        raise ValueError('Expected exactly one STACK section')
    section = matches[0]
    if (section.Characteristics != 0xc0000040 or section.Misc_VirtualSize != SIZE or
            section.SizeOfRawData != SIZE or section.get_data() != bytes(SIZE)):
        raise ValueError('Expected 512 file-backed zero bytes of writable initialized STACK data')
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type and section.VirtualAddress <= entry.rva < section.VirtualAddress + SIZE:
                raise ValueError('Unexpected base relocation inside STACK')
    return section.VirtualAddress


def build(root, original):
    if section_rva(original) != 0x24d000:
        raise ValueError('Original STACK placement differs')
    manifest = compile_sources(root, [SOURCE])
    item = json.loads(manifest.read_text())['objects'][SOURCE]
    if item['exit_code']:
        raise ValueError('Could not compile the STACK data owner')
    obj = inside(root, item['object'])
    raw = obj.read_bytes()
    if sha(raw) != item['sha256']:
        raise ValueError('STACK object differs from its build manifest')
    coff = Coff(raw)
    names = [raw[20 + 40*i:28 + 40*i].rstrip(b'\0') for i in range(len(coff.sections))]
    if names != [b'.drectve', b'.debug$S', b'STACK', b'.debug$T']:
        raise ValueError('Unexpected section in STACK data owner')
    index = names.index(b'STACK')
    sect = coff.sections[index]
    public = [(s['name'], s['section'], s['value'], s['type']) for s in coff.symbols.values()
              if s['storage'] == 2]
    if (sect['flags'] != 0xc0400040 or
            sect['data'] != bytes(SIZE) or sect['relocations'] or
            public != [('_g_windowsStackSection', index + 1, 0, 0)]):
        raise ValueError('Compiled STACK contribution differs from the section recipe')
    return obj, [manifest, inside(root, item['log']), obj]
