"""Check the common menu/text stack slot and the two dispatcher tick loops."""
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM
import pefile

from game_state_numeric import readonly
from import_thunks import relocated_operands
from windows_debug import FPO, debug_overlay

ORIGINAL = {
    '_Game_StateDispatcher': 0x4172b0,
    '_Menu_Tick': 0x402c00,
    '_Menu_Shutdown': 0x4038f0,
    '_sprintf': 0x4695c0,
    '_Font_DrawText': 0x456660,
}


def dispatcher_observations(raw, addresses):
    image = pefile.PE(data=raw)
    base = image.OPTIONAL_HEADER.ImageBase
    start = addresses['_Game_StateDispatcher']
    rows = [r for r in FPO.iter_unpack(debug_overlay(raw)[2]) if r[0] == start - base]
    if len(rows) != 1 or rows[0][2:] != (28, 0, 0x1410):
        raise ValueError('Unexpected dispatcher stack frame')
    size = rows[0][1]
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    code = list(md.disasm(image.get_data(start - base, size), start))
    if not code or code[-1].address + code[-1].size != start + size:
        raise ValueError('Incomplete dispatcher decode')
    ops = [(i.mnemonic, i.op_str) for i in code]
    if (ops[0] != ('sub', 'esp, 0x70') or
            ops[4:8] != [('push', r) for r in ('ebx', 'esi', 'edi', 'ebp')]):
        raise ValueError('Unexpected dispatcher local allocation or register saves')

    def call(name):
        sites = [j for j, i in enumerate(code) if i.mnemonic == 'call' and
                 i.operands[0].type == X86_OP_IMM and i.operands[0].imm == addresses[name]]
        if len(sites) != 1:
            raise ValueError('Expected one dispatcher call to ' + name)
        return sites[0]

    menu = call('_Menu_Tick')
    skip = code[menu - 1]
    if (ops[menu - 2] != ('cmp', 'eax, 1') or skip.mnemonic != 'jne' or
            skip.operands[0].type != X86_OP_IMM):
        raise ValueError('Missing inactive menu path')
    target = next((j for j in range(menu, call('_Menu_Shutdown'))
                   if code[j].address == skip.operands[0].imm), None)
    # The entry ESP is 112 local bytes and four saved registers above ESP here.
    if target is None or ops[target] != ('mov', 'esi, dword ptr [esp + 0x1c]'):
        raise ValueError('Unexpected inactive menu slot')
    fmt, draw = call('_sprintf'), call('_Font_DrawText')
    if (code[fmt - 3].mnemonic != 'push' or code[fmt - 3].operands[0].type != X86_OP_IMM or
            ops[fmt - 2:fmt] != [('lea', 'eax, [esp + 0x20]'), ('push', 'eax')] or
            ops[fmt + 1] != ('add', 'esp, 8') or ops[draw - 5] != ('push', 'eax') or
            ops[draw - 3:draw] != [('lea', 'edx, [esp + 0x24]'), ('push', 'ecx'), ('push', 'edx')] or
            ops[draw + 1] != ('add', 'esp, 0x10')):
        raise ValueError('Unexpected dispatcher message arguments')

    # The two tick loops compare before storing. Each has an entry and back edge.
    compares = [j for j, i in enumerate(code) if i.mnemonic == 'fcom' and
                len(i.operands) == 1 and i.operands[0].type == X86_OP_MEM and i.operands[0].size == 8]
    if len(compares) != 4:
        raise ValueError('Unexpected dispatcher tick comparison count')
    values = set()
    sites = set()
    for j, mask in zip(compares, ('ah, 0x41', 'ah, 0x41', 'ah, 1', 'ah, 1')):
        ins = code[j]
        memory = ins.operands[0].mem
        if (memory.base or memory.index or code[j + 1].mnemonic != 'fstp' or
                ops[j + 2:j + 4] != [('fnstsw', 'ax'), ('test', mask)]):
            raise ValueError('Unexpected dispatcher tick comparison or rounding')
        values.add(memory.disp)
        sites.add(ins.address - base + ins.disp_offset)
    if len(values) != 1:
        raise ValueError('Dispatcher tick comparisons use different constants')
    threshold = values.pop()
    if readonly(image, threshold - base, 8) != struct.pack('<d', 1.0):
        raise ValueError('Unexpected dispatcher tick threshold')
    if {r for r in relocated_operands(image) if image.get_dword_at_rva(r) == threshold} != sites:
        raise ValueError('Unexpected number or location of dispatcher threshold references')
    return dict(stack_window_bytes=100, tick_threshold_va=threshold, tick_operand_rvas=sorted(sites))


def verify_linked(original, linked, symbols):
    expected = dispatcher_observations(original, ORIGINAL)
    if expected['tick_threshold_va'] != 0x4797c8:
        raise ValueError('Original dispatcher tick threshold moved')
    addresses = {name: symbols[name]['address'] for name in ORIGINAL}
    return dispatcher_observations(linked, addresses)
