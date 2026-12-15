"""Authenticate the hand-scheduled graphics resource frames for production LINK."""

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

from matching_core import compare_function
from windows_debug import FPO, bind_compiler_frame, debug_overlay, verify_linked_c_successor

SOURCE = 'decomp/src/graphics_resources.c'
SCENE = '_Gfx_DrawResourceScene'
SECONDARY = '_Gfx_SecondaryResourceOpNative'
SCENE_REGION = (0x5e760, 284, 104, 3)
REGIONS = {
    SECONDARY: (0x5f7b0, 245, 0, 2),
}


def bind_frames(data, frames):
    if set(frames) != set(REGIONS):
        raise ValueError('Graphics resource frame binding requires all complete bodies')
    for symbol, (_, size, _, arguments) in REGIONS.items():
        data = bind_compiler_frame(data, symbol, (0, size, 0, arguments, 0), frames[symbol])
    return data


def original_frame(symbol, code, va, bake_control):
    _, size, local_bytes, arguments = SCENE_REGION if symbol == SCENE else REGIONS[symbol]
    if symbol == SCENE:
        prologue = [
            ('sub', 'esp, 0x68'), ('cmp', f'dword ptr [{bake_control:#x}], 1'),
            ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'), ('push', 'ebp'),
        ]
        returns = 1
    else:
        prologue = [
            ('push', 'ebx'), ('push', 'esi'), ('mov', 'esi, dword ptr [esp + 0x10]'),
            ('push', 'edi'), ('mov', 'edi, dword ptr [esp + 0x10]'), ('push', 'ebp'),
        ]
        returns = 3
    epilogue = [('pop', reg) for reg in ('ebp', 'edi', 'esi', 'ebx')]
    if local_bytes:
        epilogue.append(('add', f'esp, {local_bytes:#x}'))
    epilogue.append(('ret', ''))

    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va))
    ops = [(i.mnemonic, i.op_str) for i in instructions]
    exits = [i + 1 for i, op in enumerate(ops) if op == ('ret', '')]
    if (ops[:len(prologue)] != prologue or len(exits) != returns or exits[-1] != len(ops) or
            any(ops[end-len(epilogue):end] != epilogue for end in exits)):
        raise ValueError('Original graphics resource frame instructions differ: ' + symbol)
    last = instructions[len(prologue) - 1]
    prologue_size = last.address + last.size - va
    # EBP is saved and reused without creating a frame chain.
    return (0, size, local_bytes // 4, arguments, prologue_size | (4 << 8) | (1 << 12))


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    frames = {}
    scene_rva, scene_size, _, _ = SCENE_REGION
    scene_frame = original_frame(SCENE, image.get_data(scene_rva, scene_size), base + scene_rva,
                                 addresses['_g_resourceBakeControl'])
    if scene_frame != (0, 284, 26, 3, 5134):
        raise ValueError('Original scene frame differs')
    for symbol, (rva, size, _, _) in REGIONS.items():
        code = image.get_data(rva, size)
        body, refs = coff.function(symbol)
        if compare_function(code, body, base + rva, refs, addresses)['state'] != 'relocation_match':
            raise ValueError('Graphics FPO requires a complete matching body: ' + symbol)
        frame = original_frame(symbol, code, base + rva, addresses['_g_resourceBakeControl'])
        if [r for r in records if rva <= r[0] < rva + size] != [(rva, *frame[1:])]:
            raise ValueError('Original graphics FPO fields differ: ' + symbol)
        frames[symbol] = frame
    bind_frames(coff.data, frames)
    return frames


def verify_linked_scene(original, linked, symbols):
    return verify_linked_c_successor(original, linked, symbols, SCENE, '_Gfx_DrawResourceInstance',
                                     'graphics_resources.obj', 0x5e760, (0, 284, 26, 3, 5134), 0x5e880)
