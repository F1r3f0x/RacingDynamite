"""Verify the original host-event frame and the compiler-owned C frame."""

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

from windows_debug import FPO, compiler_frame_offset, debug_overlay

SOURCE = 'decomp/src/platform.c'
SYMBOL = '_Game_ProcessNetworkHostEvents'
RVA = 0x17d20
SIZE = 366


def original_frame(code, va, event_address):
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va))
    operations = [(i.mnemonic, i.op_str) for i in instructions]
    prologue = [
        ('sub', 'esp, 0x64'), ('mov', f'eax, dword ptr [{event_address:#x}]'),
        ('cmp', 'eax, 0x64'), ('nop', ''), ('push', 'ebx'), ('push', 'ebp'),
    ]
    epilogue = [('pop', 'ebp'), ('pop', 'ebx'), ('add', 'esp, 0x64'), ('ret', '')]
    if (len(code) != SIZE or operations[:len(prologue)] != prologue or
            operations[-len(epilogue):] != epilogue or operations.count(('ret', '')) != 1):
        raise ValueError('Original host-event frame instructions differ')
    last = instructions[len(prologue) - 1]
    prologue_size = last.address + last.size - va
    # The frame omits an EBP chain and uses EBP as a working register.
    return (0, SIZE, 100 // 4, 0, prologue_size | (2 << 8) | (1 << 12))


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    va = image.OPTIONAL_HEADER.ImageBase + RVA
    code = image.get_data(RVA, SIZE)
    frame = original_frame(code, va, addresses['_g_gameNetworkEventCode'])
    records = [r for r in FPO.iter_unpack(debug_overlay(original)[2]) if RVA <= r[0] < RVA + SIZE]
    if records != [(RVA, *frame[1:])]:
        raise ValueError('Original host-event FPO fields differ')

    body, _ = coff.function(SYMBOL)
    sections = [s for s in coff.sections if s['relocations'] == [(0, SYMBOL, 7)] and s['size'] == FPO.size]
    if len(sections) != 1:
        raise ValueError('Expected one compiler-owned host-event FPO record')
    compiled = FPO.unpack(sections[0]['data'])
    addend, code_bytes, _, parameters, attributes = compiled
    prologue = attributes & 0xff
    if addend or code_bytes != len(body) or parameters or not 0 < prologue <= code_bytes:
        raise ValueError('Compiler host-event FPO does not describe the complete no-argument C body')
    compiler_frame_offset(coff.data, SYMBOL, compiled)
    return dict(original=frame, compiled=compiled)
