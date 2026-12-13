"""Authenticate the complete Stage 3 frame and its existing writable SRF format."""
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

from matching_core import compare_function
from windows_debug import FPO, bind_compiler_frame, debug_overlay

SOURCE = 'decomp/src/race.c'
SYMBOL = '_Race_LoadStage3'
RVA, SIZE = 0x18c40, 386
FRAME = (0, SIZE, 13, 0, 4 | (1 << 8))
FORMAT_SOURCE = 'decomp/src/race_scene_init.c'
FORMAT_SYMBOL = '_g_sceneSurfaceFormat'
FORMAT_RVA = 0x989fc
FORMAT = b'LEVELS\\%s%s.SRF\0'
POOLED_FORMAT = '??_C@_0BA@EGOK@LEVELS?2?$CFs?$CFs?4SRF?$AA@'


def original_frame(code, address):
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, address))
    ops = [(i.mnemonic, i.op_str) for i in instructions]
    if (len(code) != SIZE or sum(i.size for i in instructions) != SIZE or
            ops[:2] != [('sub', 'esp, 0x34'), ('push', 'edi')] or
            ops[-3:] != [('pop', 'edi'), ('add', 'esp, 0x34'), ('ret', '')] or
            ops.count(('ret', '')) != 1 or sum(m == 'call' for m, _ in ops) != 24 or
            [(m, o) for m, o in ops if m == 'pop'] != [('pop', 'edi')] or
            any(m in ('enter', 'leave', 'retf', 'pushal', 'popal') or
                m == 'push' and o in ('ebp', 'ebx', 'esi', 'esp') or
                m == 'sub' and o.startswith('esp,') and o != 'esp, 0x34' or
                m in ('mov', 'lea', 'and') and o.startswith(('esp,', 'ebp,'))
                for m, o in ops)):
        raise ValueError('Original Stage 3 frame boundaries or call extent differ')
    last = instructions[1]
    result = (0, len(code), 52 // 4, 0, last.address + last.size - address | (1 << 8))
    if result != FRAME:
        raise ValueError('Original Stage 3 frame layout differs')
    return result


def bind_frame(raw, frame):
    if tuple(frame) != FRAME:
        raise ValueError('Stage 3 frame differs from its native layout')
    return bind_compiler_frame(raw, SYMBOL, (0, SIZE, 0, 0, 0), frame)


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    va = image.OPTIONAL_HEADER.ImageBase + RVA
    code = image.get_data(RVA, SIZE)
    body, refs = coff.function(SYMBOL)
    if compare_function(code, body, va, refs, addresses)['state'] != 'relocation_match':
        raise ValueError('Stage 3 frame requires the complete matching body')
    frame = original_frame(code, va)
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    if [r for r in records if RVA <= r[0] < RVA + SIZE] != [(RVA, *frame[1:])]:
        raise ValueError('Original Stage 3 FPO fields differ')
    bind_frame(coff.data, frame)
    return frame


def format_span(image, rva):
    section = image.get_section_by_rva(rva)
    if (section is None or section.Name.rstrip(b'\0') != b'.data' or
            section.Characteristics != 0xc0000040 or
            rva + len(FORMAT) > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData) or
            image.get_data(rva, len(FORMAT)) != FORMAT or
            any(e.type and rva - 3 <= e.rva < rva + len(FORMAT)
                for block in image.DIRECTORY_ENTRY_BASERELOC for e in block.entries)):
        raise ValueError('Stage 3 format must retain its complete writable non-pointer initializer')


def verify_format_owner(coff, original, addresses):
    image = pefile.PE(data=original)
    if addresses.get(FORMAT_SYMBOL) != image.OPTIONAL_HEADER.ImageBase + FORMAT_RVA:
        raise ValueError('Stage 3 format address correspondence differs')
    format_span(image, FORMAT_RVA)
    definitions = [s for s in coff.symbols.values() if s['name'] == FORMAT_SYMBOL and s['section'] > 0]
    if len(definitions) != 1:
        raise ValueError('Stage 3 format requires its single existing source owner')
    definition = definitions[0]
    section = coff.sections[definition['section'] - 1]
    start, end = definition['value'], definition['value'] + len(FORMAT)
    if (definition['storage'] != 2 or definition['type'] or section['flags'] & 0xe00000e0 != 0xc0000040 or
            not 0 <= start < end <= section['size'] or section['data'][start:end] != FORMAT or
            any(start - 3 <= site < end for site, _, _ in section['relocations'])):
        raise ValueError('Compiled Stage 3 format storage, permissions or initializer differs')
    return dict(source=FORMAT_SOURCE, symbol=FORMAT_SYMBOL, initialized_bytes=len(FORMAT),
                original_rva=FORMAT_RVA, writable=True, new_storage=False)


def verify_linked_format(original, linked, symbols):
    native, image = pefile.PE(data=original), pefile.PE(data=linked)
    format_span(native, FORMAT_RVA)
    record = symbols[FORMAT_SYMBOL]
    rva = record['address'] - image.OPTIONAL_HEADER.ImageBase
    section = image.get_section_by_rva(rva)
    if (record['owner'] != 'race_scene_init.obj' or record['function'] or section is None or
            record['segment'] != image.sections.index(section) + 1 or
            record['offset'] != rva - section.VirtualAddress):
        raise ValueError('Linked Stage 3 format owner or public position differs')
    format_span(image, rva)
    return dict(initialized_bytes=len(FORMAT), original_rva=FORMAT_RVA, linked_rva=rva,
                writable=True, original_absolute_placement_recovered=rva == FORMAT_RVA)
