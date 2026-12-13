"""Verify the complete native-order menu raster globals emitted by ordinary C."""
import json
from pathlib import Path
import struct

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

from linked_private import fixups
from matching_build import input_hashes
from matching_core import Coff, sha
from windows_tracking import inside, inventory

TARGET_SHA = '7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
SOURCE, OWNER = 'decomp/src/menu.c', 'menu.obj'
RVA, SIZE, FLAGS = 0xbcc40, 284, 0xc0400040
FIELDS = (
    ('_g_menuDrawPitch', 0, 4, 0x11a4, 'extern volatile int32_t g_menuDrawPitch;'),
    ('_g_menuDrawSurface', 4, 4, 0x119f, 'extern uint8_t * volatile g_menuDrawSurface;'),
    ('_g_menuCharRemapTable', 8, 256, 0x10b6, 'extern uint8_t g_menuCharRemapTable[256];'),
    ('_g_menuGlyphRemapLower', 264, 4, 0x1272, 'extern volatile int32_t g_menuGlyphRemapLower;'),
    ('_g_menuBackgroundNodeTail', 268, 4, 0x1064,
     'extern MenuBackgroundNode ** volatile g_menuBackgroundNodeTail;'),
    ('_g_menuBackgroundBuffer', 272, 4, 0x1095, 'extern void * volatile g_menuBackgroundBuffer;'),
    ('_g_menuGlyphRemapUpper', 276, 4, 0x126d, 'extern volatile int32_t g_menuGlyphRemapUpper;'),
    ('_g_menuSpanRemapMode', 280, 4, 0x11e0, 'extern volatile int32_t g_menuSpanRemapMode;'),
)


def stored_region(raw, records=None):
    """Validate physical linked storage and actual map identities, not a search."""
    image = pefile.PE(data=raw)
    base = image.OPTIONAL_HEADER.ImageBase
    if records is None:
        address = base + RVA
    else:
        first = records.get(FIELDS[0][0])
        if not first:
            raise ValueError('Missing menu raster pitch identity')
        address = first['address']
    rva = address - base
    section = image.get_section_by_rva(rva)
    if (image.FILE_HEADER.Machine != 0x14c or image.OPTIONAL_HEADER.Magic != 0x10b or
            section is None or section.Name.rstrip(b'\0') != b'.data' or
            section.Characteristics != 0xc0000040 or address % 8 or
            rva + SIZE > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData)):
        raise ValueError('Menu raster state must be complete aligned file-backed writable data')
    if image.get_data(rva, SIZE) != bytes(SIZE):
        raise ValueError('Complete menu raster zero initializer differs')
    highlow = fixups(image, raw)
    if any(rva - 3 <= site < rva + SIZE for site in highlow):
        raise ValueError('Stored HIGHLOW overlaps menu raster numeric state')
    if records is not None:
        segment = image.sections.index(section) + 1
        for name, offset, _, _, _ in FIELDS:
            row = records.get(name)
            if (not row or row['owner'] != OWNER or row['function'] or row['segment'] != segment or
                    row['address'] != address + offset or
                    row['offset'] != rva + offset - section.VirtualAddress):
                raise ValueError('Linked menu raster owner/field offset differs: ' + name)
        names = {x[0] for x in FIELDS}
        if any(address <= row['address'] < address + SIZE and name not in names
               for name, row in records.items()):
            raise ValueError('Foreign map identity overlaps menu raster state')
    return dict(rva=rva, bytes=SIZE, alignment=8, fields=len(FIELDS),
                incoming_highlow_operands=sum(address <= struct.unpack('<I', image.get_data(site, 4))[0]
                                             < address + SIZE for site in highlow))


def authenticate(root, original):
    if sha(original) != TARGET_SHA:
        raise ValueError('Menu raster original image identity differs')
    result = stored_region(original)
    if result['incoming_highlow_operands'] != 70:
        raise ValueError('Original menu raster incoming inventory differs')
    target = pefile.PE(data=original)
    base = target.OPTIONAL_HEADER.ImageBase
    globals_ = json.loads((root/'decomp/matching.json').read_text())['global_symbols']
    header = (root/'decomp/include/menu.h').read_text()
    ranges = [r for f in inventory(root) if f['source_path'] == SOURCE for r in f['code_ranges']]
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    decoded = {}
    for name, offset, _, instruction_rva, declaration in FIELDS:
        entry = globals_.get(name)
        if (not entry or entry['va'] != base + RVA + offset or
                not inside(root, entry['evidence']).is_file() or declaration not in header):
            raise ValueError('Menu raster original binding or typed declaration differs: ' + name)
        owners = [r for r in ranges if r['rva'] <= instruction_rva < r['rva'] + r['byte_size']]
        if len(owners) != 1:
            raise ValueError('Menu raster witness lacks one original code owner')
        owner = owners[0]
        if owner['rva'] not in decoded:
            decoded[owner['rva']] = {i.address-base: i for i in decoder.disasm(
                target.get_data(owner['rva'], owner['byte_size']), base + owner['rva'])}
        ins = decoded[owner['rva']].get(instruction_rva)
        address = base + RVA + offset
        if ins is None or not any(op.type == X86_OP_MEM and op.mem.disp == address or
                                  ins.mnemonic == 'mov' and op.type == X86_OP_IMM and op.imm == address
                                  for op in ins.operands):
            raise ValueError('Original instruction does not bind menu raster view: ' + name)
    return result


def validate_object(raw):
    c = Coff(raw)
    sections = [(i, s) for i, s in enumerate(c.sections, 1)
                if c.take(20 + 40*(i-1), 8) == b'.data$RZ']
    if len(sections) != 1:
        raise ValueError('Expected one complete menu .data$RZ contribution')
    index, section = sections[0]
    if (section['size'] != SIZE or section['data'] != bytes(SIZE) or
            section['flags'] != FLAGS or section['relocations']):
        raise ValueError('Compiled menu raster extent/flags/numeric initializer differs')
    definitions = [s for s in c.symbols.values() if s['section'] == index and s['storage'] == 2]
    expected = {name: offset for name, offset, _, _, _ in FIELDS}
    if (len(definitions) != 8 or {s['name']: s['value'] for s in definitions} != expected or
            any(s['type'] for s in definitions)):
        raise ValueError('Compiled menu raster real global layout differs')
    if any(s['section'] == index and s['storage'] != 2 and
           not (s['storage'] == 3 and s['name'] == '.data$RZ' and s['value'] == 0 and s['type'] == 0)
           for s in c.symbols.values()):
        raise ValueError('Unexpected private identity inside menu raster contribution')
    return dict(source=SOURCE, section='.data$RZ', initialized_bytes=SIZE,
                strong_real_globals=8, alignment=8, contribution_code_bytes=0,
                synthetic_alias_objects=0, original_allocation_extents_proven=False)


def validate_manifest(root, manifest_path):
    manifest = json.loads(Path(manifest_path).read_text())
    if manifest['inputs'] != input_hashes(root):
        raise ValueError('Stale menu raster production inputs')
    item = manifest['objects'].get(SOURCE)
    if not item or item['exit_code'] or not item['sha256']:
        raise ValueError('Menu raster requires its complete compiled menu owner')
    raw = inside(root, item['object']).read_bytes()
    if sha(raw) != item['sha256']:
        raise ValueError('Compiled menu owner hash differs')
    return validate_object(raw)


def verify_linked(root, original, linked, records, manifest_path):
    native = authenticate(root, original)
    compiled = validate_manifest(root, manifest_path)
    actual = stored_region(linked, records)
    # This ordering also permits the original intervening CRT contributions;
    # no invented adjacency or pre/post padding is required.
    sprite = records.get('_Ignition_TransformedSpriteScratch')
    zero = records.get('_Ignition_ZeroFillRegion')
    pitch = records[FIELDS[0][0]]['address']
    if (not sprite or not zero or sprite['address'] + 116 > pitch or pitch + SIZE > zero['address']):
        raise ValueError('Menu raster RZ must follow renderer RI and precede zero-fill ZA')
    return dict(original=native, compiled=compiled, linked=actual,
                known_relative_bytes=SIZE, whole_executable_equality=False,
                original_source_language='unknown')
