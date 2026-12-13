"""Authenticate the complete perspective sorter's native cdecl frame."""
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

from matching_core import compare_function
from windows_debug import FPO, bind_compiler_frame, debug_overlay

SOURCE = 'decomp/src/lisa3d.c'
SYMBOL = '_Lisa_SortPerspectiveTriangle'
RVA, SIZE = 0x512e0, 388
FRAME = (0, SIZE, 2, 1, 14 | (4 << 8) | (1 << 12))


def original_frame(code, address, work, current):
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, address))
    ops = [(i.mnemonic, i.op_str) for i in instructions]
    prologue = [('sub', 'esp, 8'), ('push', 'ebx'), ('push', 'esi'),
                ('mov', 'esi, dword ptr [esp + 0x14]'), ('push', 'edi'),
                ('push', 'ebp'), ('add', 'esi, 8')]
    epilogue = [('mov', f'eax, dword ptr [{work + 8:#x}]'), ('pop', 'ebp'), ('pop', 'edi'),
                ('mov', f'dword ptr [{current + 8:#x}], eax'),
                ('mov', f'eax, dword ptr [{work + 12:#x}]'), ('pop', 'esi'), ('pop', 'ebx'),
                ('mov', f'dword ptr [{current + 12:#x}], eax'), ('add', 'esp, 8'),
                ('mov', f'dword ptr [{current + 16:#x}], ecx'), ('ret', '')]
    stack = [(m, o) for m, o in ops if m in ('push', 'pop', 'pushal', 'popal', 'call', 'ret',
                                            'retf', 'enter', 'leave') or
             m in ('sub', 'add', 'mov', 'lea', 'and') and o.startswith('esp,')]
    expected_stack = [('sub', 'esp, 8'), ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'),
                      ('push', 'ebp'), ('pop', 'ebp'), ('pop', 'edi'), ('pop', 'esi'),
                      ('pop', 'ebx'), ('add', 'esp, 8'), ('ret', '')]
    if (len(code) != SIZE or sum(i.size for i in instructions) != SIZE or
            ops[:len(prologue)] != prologue or ops[-len(epilogue):] != epilogue or
            stack != expected_stack):
        raise ValueError('Original perspective sorter frame boundaries differ')
    last = instructions[len(prologue) - 1]
    result = (0, len(code), 8 // 4, 1, last.address + last.size - address | (4 << 8) | (1 << 12))
    if result != FRAME:
        raise ValueError('Original perspective sorter prologue extent differs')
    return result


def bind_frame(data, frame):
    if tuple(frame) != FRAME:
        raise ValueError('Perspective sorter frame differs from the derived native layout')
    return bind_compiler_frame(data, SYMBOL, (0, SIZE, 0, 1, 0), frame)


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    code = image.get_data(RVA, SIZE)
    body, refs = coff.function(SYMBOL)
    if compare_function(code, body, base + RVA, refs, addresses)['state'] != 'relocation_match':
        raise ValueError('Perspective sorter frame requires the complete matching body')
    frame = original_frame(code, base + RVA, addresses['_g_lisaPerspectiveSortWork'],
                           addresses['_g_lisaPerspectiveCurrentVertex'])
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    if [r for r in records if RVA <= r[0] < RVA + SIZE] != [(RVA, *frame[1:])]:
        raise ValueError('Original perspective sorter FPO fields differ')
    bind_frame(coff.data, frame)
    return frame
