"""Derive the matched joystick initializer's native eight-byte stack frame."""
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

from matching_core import compare_function
from windows_debug import FPO, bind_compiler_frame, debug_overlay

SOURCE = 'decomp/src/joystick.c'
SYMBOL = '_Joystick_InitDevices'
RVA, SIZE = 0x596a0, 885
FRAME = (0, SIZE, 2, 0, 11 | (3 << 8))


def original_frame(code, address, positions, devices):
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, address))
    ops = [(i.mnemonic, i.op_str) for i in instructions]
    prologue = [('sub', 'esp, 8'), ('mov', f'eax, {positions:#x}'),
                ('push', 'ebx'), ('push', 'esi'), ('push', 'edi')]
    epilogue = [('mov', 'eax, 1'), ('pop', 'edi'),
                ('mov', f'dword ptr [{devices + 4:#x}], 1'),
                ('pop', 'esi'), ('pop', 'ebx'), ('add', 'esp, 8'), ('ret', '')]
    if (len(code) != SIZE or sum(i.size for i in instructions) != SIZE
            or ops[:len(prologue)] != prologue or ops[-len(epilogue):] != epilogue
            or ops.count(('ret', '')) != 1):
        raise ValueError('Original joystick frame boundaries differ')
    last = instructions[len(prologue) - 1]
    result = (0, len(code), 8 // 4, 0, last.address + last.size - address | (3 << 8))
    if result != FRAME:
        raise ValueError('Original joystick prologue extent differs')
    return result


def bind_frame(data, frame):
    if tuple(frame) != FRAME:
        raise ValueError('Joystick frame binding differs from derived native frame')
    return bind_compiler_frame(data, SYMBOL, (0, SIZE, 0, 0, 0), frame)


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    code = image.get_data(RVA, SIZE)
    body, refs = coff.function(SYMBOL)
    if compare_function(code, body, base + RVA, refs, addresses)['state'] != 'relocation_match':
        raise ValueError('Joystick frame requires the complete matching initializer')
    frame = original_frame(code, base + RVA, addresses['_g_joystickPositions'], addresses['_g_joystickDevices'])
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    if [r for r in records if RVA <= r[0] < RVA + SIZE] != [(RVA, *frame[1:])]:
        raise ValueError('Original joystick FPO fields differ')
    bind_frame(coff.data, frame)
    return frame
