"""Authenticate the mesh replacement's borrowed stack and native FPO fields."""
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

from matching_core import compare_function
from windows_debug import FPO, bind_compiler_frame, debug_overlay

SOURCE = 'decomp/src/race_dynamics.c'
SYMBOL = '_Race_ResetVehicleMesh'
RVA, SIZE = 0x269a0, 403
FRAME = (0, SIZE, 1, 1, 24 | (4 << 8) | (1 << 12))


def original_frame(code, address, players):
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, address))
    ops = [(i.mnemonic, i.op_str) for i in instructions]
    prologue = [('mov', 'ecx, dword ptr [esp + 4]'), ('sub', 'esp, 4'),
                ('push', 'ebx'), ('lea', 'eax, [ecx + ecx*8]'), ('push', 'esi'),
                ('mov', f'ebx, dword ptr [{players:#x}]'), ('push', 'edi'),
                ('lea', 'edx, [ecx + eax*2]'), ('push', 'ebp'), ('nop', '')]
    epilogue = [('pop', 'ebp'), ('pop', 'edi'), ('pop', 'esi'), ('pop', 'ebx'),
                ('add', 'esp, 4'), ('ret', '')]
    if (len(code) != SIZE or sum(i.size for i in instructions) != SIZE or
            ops[:len(prologue)] != prologue or ops[-len(epilogue):] != epilogue or
            ops.count(('ret', '')) != 1 or ops.count(('nop', '')) != 1 or
            sum(m == 'call' for m, _ in ops) != 8):
        raise ValueError('Original mesh replacement frame boundaries differ')
    last = instructions[len(prologue) - 1]
    result = (0, len(code), 4 // 4, 1, last.address + last.size - address | (4 << 8) | (1 << 12))
    if result != FRAME:
        raise ValueError('Original mesh replacement prologue extent differs')
    return result


def bind_frame(data, frame):
    if tuple(frame) != FRAME:
        raise ValueError('Mesh replacement frame differs from its native layout')
    return bind_compiler_frame(data, SYMBOL, (0, SIZE, 0, 1, 0), frame)


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    va = image.OPTIONAL_HEADER.ImageBase + RVA
    code = image.get_data(RVA, SIZE)
    body, refs = coff.function(SYMBOL)
    if compare_function(code, body, va, refs, addresses)['state'] != 'relocation_match':
        raise ValueError('Mesh replacement frame requires the complete matching body')
    frame = original_frame(code, va, addresses['_g_pGamePlayers'])
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    if [r for r in records if RVA <= r[0] < RVA + SIZE] != [(RVA, *frame[1:])]:
        raise ValueError('Original mesh replacement FPO fields differ')
    bind_frame(coff.data, frame)
    return frame
