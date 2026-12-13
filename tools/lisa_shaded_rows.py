"""Native shaded rows, explicit C bridges, and authenticated absence of an FPO row."""
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

from matching_core import Coff, compare_function, sha
from windows_debug import FPO, debug_overlay

SOURCE = 'decomp/src/lisa3d.c'
SYMBOL = '_Lisa_DrawShadedTriangleRows'
PARENT = '_Lisa_DrawRasterShadedTriangle'
PACKET = '_g_lisaShadedTrianglePacket'
RVA, SIZE = 0x535ab, 485
TARGET_SHA256 = '7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
# Existing authenticated state correspondences, not inferred from relocation sites.
BINDINGS = {'_g_lisaShadedTriangleWork': 0x4b3d20, '_g_lisaShadedTriangleRows': 0x4b3d8c,
            '_g_lisaRasterCommandClip': 0x49c9fc, '_g_lisaRasterCommandFrame': 0x49c9f0,
            '_g_lisaRasterCommandLookup': 0x49c9f8, '_g_lisaRasterizerWidth': 0x49ca3c,
            PACKET: 0x4b3ce8}
FPO_FLAGS = 0x42101048
LNK_REMOVE = 0x800


def verify_body(coff, original):
    if sha(original) != TARGET_SHA256:
        raise ValueError('Shaded-row evidence requires the authenticated target')
    image = pefile.PE(data=original, fast_load=True)
    body, refs = coff.function(SYMBOL)
    if compare_function(image.get_data(RVA, SIZE), body, 0x400000 + RVA, refs, BINDINGS)['state'] != 'relocation_match':
        raise ValueError('Shaded rows require the complete matching native body')
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    if any(row[0] < RVA + SIZE and row[0] + row[1] > RVA for row in records):
        raise ValueError('Original shaded-row extent has an unexpected FPO record')


def fpo_slot(coff, removed):
    sections = [(i, s) for i, s in enumerate(coff.sections)
                if coff.take(20 + i * 40, 8) == b'.debug$F' and
                any(name == SYMBOL for _, name, _ in s['relocations'])]
    if len(sections) != 1:
        raise ValueError('Shaded rows require exactly one compiler FPO placeholder')
    index, section = sections[0]
    if (section['flags'] != FPO_FLAGS | (LNK_REMOVE if removed else 0) or
            section['size'] != FPO.size or section['data'] != FPO.pack(0, SIZE, 0, 0, 0) or
            section['relocations'] != [(0, SYMBOL, 7)]):
        raise ValueError('Shaded-row FPO placeholder, flags or ownership differs')
    return index


def verify_bridges(coff):
    code, refs = coff.function(PARENT)
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, 0))
    if sum(i.size for i in instructions) != len(code):
        raise ValueError('Shaded parent must retain its complete instruction extent')
    positions = {i.address: n for n, i in enumerate(instructions)}
    calls = [(at, kind) for at, name, kind in refs if name == SYMBOL]
    if len(calls) != 5:
        raise ValueError('Shaded parent must retain all five native calls')
    for at, kind in calls:
        index = positions.get(at - 1, -1)
        if kind != 20 or index < 2 or index + 1 >= len(instructions):
            raise ValueError('Shaded-row call must have its native REL32 bridge')
        group = instructions[index - 2:index + 2]
        if ([(i.mnemonic, i.size) for i in group] != [('pushal', 1), ('mov', 5), ('call', 5), ('popal', 1)] or
                group[1].op_str != 'esi, 0' or
                group[1].address != group[0].address + 1 or
                group[2].address != group[1].address + 5 or
                group[3].address != group[2].address + 5 or
                [(site, name, typ) for site, name, typ in refs
                 if group[0].address <= site < group[3].address + 1] !=
                [(group[1].address + 1, PACKET, 6), (at, SYMBOL, 20)]):
            raise ValueError('Shaded-row bridge must preserve registers and publish the existing packet in ESI')
    return dict(calls=len(calls), parent_bytes=len(code), input_register='ESI', saved_registers='PUSHAD/POPAD',
                new_runtime_wrapper=False)


def verify_call_owner(source, symbol, refs):
    if any(name == SYMBOL and (source != SOURCE or symbol != PARENT or kind != 20)
           for _, name, kind in refs):
        raise ValueError('Unadapted or foreign shaded-row code reference')


def verify_object(coff, original, addresses):
    if any(addresses.get(name) != va for name, va in BINDINGS.items()):
        raise ValueError('Shaded-row state correspondence differs')
    verify_body(coff, original)
    fpo_slot(coff, False)
    return dict(native_bytes=SIZE, original_rva=RVA, original_fpo_absent=True,
                **verify_bridges(coff))


def discard_compiler_fpo(raw, original):
    coff = Coff(raw)
    verify_body(coff, original)
    index = fpo_slot(coff, False)
    result = bytearray(raw)
    struct.pack_into('<I', result, 20 + index * 40 + 36, FPO_FLAGS | LNK_REMOVE)
    return bytes(result)


def verify_discarded_fpo(coff, index, original, source):
    if source != SOURCE:
        raise ValueError('A foreign source cannot omit a shaded-row FPO record')
    verify_body(coff, original)
    if fpo_slot(coff, True) != index:
        raise ValueError('A foreign debug contribution cannot be discarded')


def verify_linked(original, linked, symbols):
    # Source-to-image instruction retention is additionally required by linked_game_code.
    if sha(original) != TARGET_SHA256:
        raise ValueError('Shaded-row linked evidence requires the authenticated target')
    image = pefile.PE(data=linked, fast_load=True)
    record = symbols[SYMBOL]
    rva = record['address'] - image.OPTIONAL_HEADER.ImageBase
    if not record['function'] or record['owner'] != 'lisa3d.obj':
        raise ValueError('Linked shaded-row code owner differs')
    frames = list(FPO.iter_unpack(debug_overlay(linked)[2]))
    if any(row[0] < rva + SIZE and row[0] + row[1] > rva for row in frames):
        raise ValueError('Synthetic FPO row remains inside the native shaded kernel')
    return dict(original_rva=RVA, linked_rva=rva, native_bytes=SIZE, original_fpo_absent=True,
                linked_fpo_absent=True, original_absolute_placement_recovered=rva == RVA)
