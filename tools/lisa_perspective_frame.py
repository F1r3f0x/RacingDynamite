"""Authenticate the perspective gradient leaf's native frame and unit operand."""
import struct

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

from matching_core import compare_function
from windows_debug import FPO, bind_compiler_frame, debug_overlay

SYMBOL = '_Lisa_InitPerspectiveGradients'
SOURCE = 'decomp/src/lisa3d.c'
RVA = 0x50f90
SIZE = 847
UNIT = '_g_lisaPerspectiveUnitScale'
UNIT_RVA = 0x7aec0


def original_frame(original, code, va):
    decode = Cs(CS_ARCH_X86, CS_MODE_32)
    instructions = list(decode.disasm(code, va))
    prefix = instructions[:10]
    suffix = instructions[-6:]
    saved = ('ebx', 'esi', 'edi', 'ebp')
    if (len(prefix) != 10 or [(i.mnemonic, i.op_str) for i in prefix[6:]] !=
            [('push', register) for register in saved] or
            (prefix[1].mnemonic, prefix[1].op_str) != ('sub', 'esp, 0x30') or
            [(i.mnemonic, i.op_str) for i in suffix] !=
            [('pop', register) for register in reversed(saved)] + [('add', 'esp, 0x30'), ('ret', '')]):
        raise ValueError('Original perspective gradient frame instructions differ')
    prologue_bytes = prefix[-1].address + prefix[-1].size - va
    # FPO_DATA uses EBP as a general-purpose register in this frameless leaf.
    frame = (0, SIZE, 48 // 4, 0, prologue_bytes | (len(saved) << 8) | (1 << 12))
    actual = [r for r in FPO.iter_unpack(debug_overlay(original)[2]) if RVA <= r[0] < RVA + SIZE]
    if actual != [(RVA, *frame[1:])]:
        raise ValueError('Original perspective gradient FPO fields differ')
    return frame


def bind_frame(data, frame):
    return bind_compiler_frame(data, SYMBOL, (0, SIZE, 0, 0, 0), frame)


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    scale = struct.pack('<f', 1.0)
    cells = [s for s in coff.symbols.values() if s['name'] == UNIT and s['section'] > 0]
    if (addresses.get(UNIT) != base + UNIT_RVA or image.get_data(UNIT_RVA, 4) != scale or
            len(cells) != 1):
        raise ValueError('Perspective gradient unit correspondence differs')
    [cell] = cells
    data = coff.sections[cell['section'] - 1]
    offset = cell['value']
    if data['data'][offset:offset + 4] != scale or any(
            offset - 3 <= at < offset + 4 for at, _, _ in data['relocations']):
        raise ValueError('Compiled perspective gradient unit differs')
    code = image.get_data(RVA, SIZE)
    body, refs = coff.function(SYMBOL)
    result = compare_function(code, body, base + RVA, refs, addresses)
    if result['state'] != 'relocation_match':
        raise ValueError('Perspective gradient FPO requires the complete matching body')
    frame = original_frame(original, code, base + RVA)
    bind_frame(coff.data, frame)
    return frame
