"""Verify the road-sequence builder's native frame and complete COFF extent."""

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

from matching_core import compare_function
from windows_debug import FPO, bind_compiler_frame, debug_overlay

SOURCE = 'decomp/src/race_road_sequence.c'
SYMBOL = '_Race_BuildRoadSequence'
RVA = 0x16250
SIZE = 4113


def bind_frame(data, frame):
    return bind_compiler_frame(data, SYMBOL, (0, SIZE, 0, 0, 0), frame)


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    va = image.OPTIONAL_HEADER.ImageBase + RVA
    code = image.get_data(RVA, SIZE)
    body, refs = coff.function(SYMBOL)
    if compare_function(code, body, va, refs, addresses)['state'] != 'relocation_match':
        raise ValueError('Road-sequence FPO requires the complete matching body')

    plc = addresses['_g_pActivePLC']
    candidates = addresses['_g_roadCandidateCount553074']
    splines = addresses['_g_TrackSplineCount']
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va))
    operations = [(i.mnemonic, i.op_str) for i in instructions]
    prologue = [
        ('sub', 'esp, 0x614'), ('xor', 'ecx, ecx'), ('mov', f'eax, dword ptr [{plc:#x}]'),
        ('nop', ''), ('mov', 'dword ptr [esp + 0x2c], ecx'), ('push', 'ebx'), ('push', 'esi'),
        ('mov', 'edx, dword ptr [eax]'), ('mov', 'dword ptr [esp + 0x18], ecx'),
        ('push', 'edi'), ('push', 'ebp'), ('cmp', 'edx, ecx'),
    ]
    epilogue = [
        ('pop', 'ebp'), ('mov', f'dword ptr [{candidates:#x}], edx'), ('pop', 'edi'),
        ('mov', f'dword ptr [{splines:#x}], eax'), ('xor', 'eax, eax'), ('pop', 'esi'),
        ('pop', 'ebx'), ('add', 'esp, 0x614'), ('ret', ''),
    ]
    if (operations[:len(prologue)] != prologue or operations[-len(epilogue):] != epilogue or
            operations.count(('ret', '')) != 1 or sum(i.size for i in instructions) != SIZE):
        raise ValueError('Original road-sequence frame boundaries differ')
    last = instructions[len(prologue) - 1]
    prologue_size = last.address + last.size - va
    frame = (0, SIZE, 0x614 // 4, 0, prologue_size | (4 << 8) | (1 << 12))
    records = [r for r in FPO.iter_unpack(debug_overlay(original)[2]) if RVA <= r[0] < RVA + SIZE]
    if records != [(RVA, *frame[1:])]:
        raise ValueError('Original road-sequence FPO fields differ')
    bind_frame(coff.data, frame)
    return frame
