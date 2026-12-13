"""Check the writable menu text placement and all 347 original references."""
import struct

import pefile

from import_thunks import relocated_operands
from menu_configuration_layout import RESOURCE_MAPS

BASE = 0x47c680
TEXT = BASE + 44
LENGTH = 0x142d
POOL = '_g_menuExtraTextStorage'
MESSAGES = '_g_menuTextResources'
CONFIG = '_g_menuConfigurationData'
CODE = {
    0x18441: ('_Game_ProcessCDPrompt', 'platform.obj'),
    0x61aa1: ('_Gfx_LoadMeshFile', 'graphics_resources.obj'),
}


def verify_pointer_sites(image, address, expected):
    actual = {}
    for site in relocated_operands(image):
        target = image.get_dword_at_rva(site)
        if address <= target < address + LENGTH:
            actual[site] = target
    if len(expected) != 347 or actual != expected:
        raise ValueError('Linked menu text pointer targets differ')


def verify_linked(original, linked, symbols, objects):
    src, img = pefile.PE(data=original), pefile.PE(data=linked)
    old_base = src.OPTIONAL_HEADER.ImageBase
    base = img.OPTIONAL_HEADER.ImageBase
    owner = symbols[POOL]
    section = img.get_section_by_rva(owner['address'] - base)
    if (not section or section.Name.rstrip(b'\0') != b'.data' or section.Characteristics != 0xc0000040 or
            owner['owner'] != 'menu.obj' or owner['function'] or owner['offset'] != 0x680 or
            owner['address'] != base + section.VirtualAddress + 0x680 or
            any(s.Name.rstrip(b'\0') == b'.mntxt' for s in img.sections)):
        raise ValueError('Incorrect menu driver tag and text placement')
    size = 44 + LENGTH
    if (0x680 + size > min(section.Misc_VirtualSize, section.SizeOfRawData) or
            img.get_data(owner['address']-base,size) != src.get_data(BASE-old_base,size)):
        raise ValueError('Menu text or driver bytes differ')
    for name in (MESSAGES, CONFIG):
        if symbols[name]['owner'] != 'menu.obj' or symbols[name]['function']:
            raise ValueError('Wrong menu pointer data owner')
    targets = {}
    for site in relocated_operands(src):
        dest = src.get_dword_at_rva(site)
        if not TEXT <= dest < TEXT + LENGTH:
            continue
        if site in CODE:
            symbol, obj = CODE[site]
            if symbols[symbol]['owner'] != obj or not symbols[symbol]['function']:
                raise ValueError('Wrong menu text code consumer')
            body, refs = objects[obj].function(symbol)
            offsets = [off for off,name,kind in refs if name == POOL and kind == 6]
            if len(offsets) != 1 or struct.unpack_from('<I',body,offsets[0])[0] != dest-BASE:
                raise ValueError('Wrong compiled menu text operand')
            mapped = symbols[symbol]['address'] - base + offsets[0]
        elif 0x7dfe8 <= site < 0x7dfe8 + 317*4:
            mapped = symbols[MESSAGES]['address'] - base + site - 0x7dfe8
        else:
            va = old_base + site
            offsets = [offset + va - start for start,length,name,offset in RESOURCE_MAPS
                       if name == 'g_menuResourceVisuals' and start <= va and va+4 <= start+length]
            if len(offsets) != 1:
                raise ValueError('Cannot identify original menu text consumer at ' + hex(va))
            mapped = symbols[CONFIG]['address'] - base + va - 0x47eae0
        if mapped in targets:
            raise ValueError('Aliased menu pointer slots')
        targets[mapped] = owner['address'] + dest - BASE
    verify_pointer_sites(img, owner['address'] + 44, targets)
    return dict(verified_bytes=size, text_bytes=LENGTH, verified_pointers=len(targets),
                original_text_va=TEXT, linked_text_va=owner['address']+44,
                original_pointer_low_words=((owner['address']+44) & 0xffff) == (TEXT & 0xffff))
