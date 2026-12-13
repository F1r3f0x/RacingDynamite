"""Verify the source-built writable LISA line tables against the original program."""
import json
import struct
from collections import Counter

import capstone
from capstone.x86 import X86_OP_MEM, X86_REG_EBX
import pefile

from matching_build import build as compile_sources
from matching_core import Coff, sha
from windows_tracking import inside, load_target


SOURCE = 'decomp/metadata/lisa_line_tables.c'
# Each tuple holds the symbol suffix, handler RVA and size, and table bank RVA.
BANKS = (
    ('Lookup', 0x4f1fb, 3357, 0xabeb0),
    ('Flat', 0x51747, 2242, 0xafe06),
    ('Shaded', 0x549a3, 3235, 0xb654c),
)
WIDTHS = (605, 1405, 605, 1405)
BANK_BYTES = 4 * sum(WIDTHS)


def check(original, raw):
    image = pefile.PE(data=original)
    base = image.OPTIONAL_HEADER.ImageBase
    fixups = Counter((r.rva, r.type) for block in image.DIRECTORY_ENTRY_BASERELOC
                     for r in block.entries if r.type)
    coff = Coff(raw)
    sections = [raw[20 + i * 40:28 + i * 40].rstrip(b'\0') for i in range(len(coff.sections))]
    if sections != [b'.drectve', b'.debug$S', b'.data', b'.debug$T']:
        raise ValueError('Unexpected section in LISA table producer')
    data = coff.sections[2]
    if data['flags'] != 0xc0400040 or data['size'] != BANK_BYTES * len(BANKS):
        raise ValueError('Wrong LISA writable data extent')
    expected_symbols = []
    expected_relocs = []
    dis = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    dis.detail = True
    for bank_index, (style, rva, size, bank_rva) in enumerate(BANKS):
        owner = '_Lisa_DrawRaster' + style + 'Line'
        bank_offset = BANK_BYTES * bank_index
        expected_symbols.extend([(owner, 0, 0), ('_g_lisa' + style + 'LineTables', 3, bank_offset)])
        body = image.get_data(rva, size)
        instructions = list(dis.disasm(body, base + rva))
        if sum(i.size for i in instructions) != size:
            raise ValueError('Incomplete LISA line handler disassembly')
        starts = {i.address for i in instructions}
        jumps = []
        for ins in instructions:
            if ins.mnemonic == 'jmp' and ins.operands[0].type == X86_OP_MEM:
                mem = ins.operands[0].mem
                if mem.base or mem.index != X86_REG_EBX or mem.scale != 4:
                    raise ValueError('Unexpected LISA line dispatch operand')
                if fixups[ins.address - base + ins.disp_offset, 3] != 1:
                    raise ValueError('Missing original table operand relocation')
                jumps.append(mem.disp)
        section = image.get_section_by_rva(bank_rva)
        if (section.Name.rstrip(b'\0') != b'.data' or not section.Characteristics & 0x80000000
                or bank_rva + BANK_BYTES > section.VirtualAddress + section.SizeOfRawData):
            raise ValueError('Original table bank is outside initialized writable data')
        expected_fixups = Counter()
        offset = 0
        tables = []
        for width in WIDTHS:
            tables.append(base + bank_rva + offset)
            entries = struct.unpack_from('<' + 'I' * width, data['data'], bank_offset + offset)
            if entries[0] or len(set(entries[1:6])) != 5 or any(v != entries[5] for v in entries[6:]):
                raise ValueError('Wrong quotient dispatch pattern')
            if not all(base + rva + v in starts for v in entries[1:6]):
                raise ValueError('A line dispatch target is outside its handler instruction boundaries')
            resolved = [0] + [base + rva + v for v in entries[1:]]
            if struct.pack('<' + 'I' * width, *resolved) != image.get_data(bank_rva + offset, width * 4):
                raise ValueError('Source-built line table differs from original')
            for slot in range(1, width):
                pos = offset + slot * 4
                expected_relocs.append((bank_offset + pos, owner, 6))
                expected_fixups[bank_rva + pos, 3] += 1
            offset += width * 4
        if jumps != tables:
            raise ValueError('Original computed jumps disagree with table order')
        actual = Counter({k: v for k, v in fixups.items() if bank_rva <= k[0] < bank_rva + BANK_BYTES})
        if actual != expected_fixups:
            raise ValueError('Original line table base relocations differ')
    public = [(s['name'], s['section'], s['value']) for s in coff.symbols.values() if s['storage'] == 2]
    if sorted(public) != sorted(expected_symbols) or sorted(data['relocations']) != expected_relocs:
        raise ValueError('Line table symbols or COFF DIR32 fields differ')


def build(root):
    source = SOURCE
    manifest = compile_sources(root, [source])
    item = json.loads(manifest.read_text())['objects'][source]
    if item['exit_code']:
        raise ValueError('Could not compile LISA line table producer')
    obj = inside(root, item['object'])
    raw = obj.read_bytes()
    if sha(raw) != item['sha256']:
        raise ValueError('LISA line table object differs from its manifest')
    check(load_target(root)[1], raw)
    return [manifest, inside(root, item['log']), obj]


def verify_linked(original, linked, symbols):
    from import_thunks import relocated_operands

    original_pe = pefile.PE(data=original)
    pe = pefile.PE(data=linked)
    base = pe.OPTIONAL_HEADER.ImageBase
    original_base = original_pe.OPTIONAL_HEADER.ImageBase
    hub = symbols['_Lisa_ExecuteRasterCommands']
    loop = symbols['_Lisa_RasterPacketLoop']
    if loop['address'] != hub['address'] + 0x94 or loop['owner'] != hub['owner']:
        raise ValueError('Incorrect linked packet loop')
    jump_operands = (
        (0x4f2f1, 0x4f33b, 0x4f38b, 0x4f3d4),
        (0x5181c, 0x51858, 0x51898, 0x518d4),
        (0x54a9f, 0x54ae9, 0x54b39, 0x54b82),
    )
    fixups = relocated_operands(pe)
    results = {}
    for (style, rva, size, bank_rva), sites in zip(BANKS, jump_operands, strict=True):
        handler = symbols['_Lisa_DrawRaster' + style + 'Line']
        bank = symbols['_g_lisa' + style + 'LineTables']
        if (handler['owner'] != 'lisa3d.obj' or not handler['function']
                or bank['owner'] != 'lisa_line_tables.obj' or bank['function']):
            raise ValueError('Incorrect linked line owner: ' + style)
        at = bank['address'] - base
        section = pe.get_section_by_rva(at)
        if (section is None or section.Name.rstrip(b'\0') != b'.data'
                or section.Characteristics != 0xc0000040
                or at + BANK_BYTES > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData)):
            raise ValueError('Line bank outside writable file-backed range')
        expected = set()
        for offset in range(0, BANK_BYTES, 4):
            word = original_pe.get_dword_at_rva(bank_rva + offset)
            value = 0
            if word:
                target = word - original_base - rva
                if not 0 <= target < size:
                    raise ValueError('Original line target outside handler')
                value = handler['address'] + target
                expected.add(at + offset)
            if pe.get_dword_at_rva(at + offset) != value:
                raise ValueError('Linked line dispatch destination differs')
        if expected != {off for off in fixups if at <= off < at + BANK_BYTES}:
            raise ValueError('Incorrect line table relocations')
        offset = 0
        for site, width in zip(sites, WIDTHS, strict=True):
            operand = handler['address'] - base + site - rva
            if (original_pe.get_dword_at_rva(site) != original_base + bank_rva + offset
                    or operand not in fixups or pe.get_dword_at_rva(operand) != bank['address'] + offset):
                raise ValueError('Incorrect line indexed jump operand')
            offset += 4 * width
        results[style] = dict(table_bytes=BANK_BYTES, highlow_relocations=len(expected), indexed_jumps=len(WIDTHS))
    return results
