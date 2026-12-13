"""Verify original and compiled frames for LISA scene rendering."""

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

from matching_core import compare_function
from windows_debug import FPO, bind_compiler_frame, debug_overlay

PERSPECTIVE = '_Lisa_TransformVertices'
PANORAMA = '_Lisa_TransformVerticesPanorama'
RENDER_SCENE = '_Lisa_RenderScene'
SELECT_HANDLERS = '_Lisa_SelectScenePolygonHandlers'
RENDER_SUBMESHES = '_Lisa_RenderVisibleSubmeshes'
ORIENTATION = '_Lisa_UpdateCameraOrientation'
COLLECT = '_Lisa_CollectVisibleObjects'
CULL = '_Lisa_CullObjects'
SPAN_TABLE = '_Lisa_GenerateTextureSpanTable'
REGIONS = {
    PERSPECTIVE: (0x49e70, 1366, 52, 0),
    PANORAMA: (0x4a3d0, 1318, 52, 0),
    '_Lisa_TransformObjectVertices': (0x4a900, 1300, 92, 5),
    '_Lisa_TransformObjectVerticesPanorama': (0x4ae20, 1295, 92, 5),
    RENDER_SCENE: (0x466d0, 502, 0, 0),
    SELECT_HANDLERS: (0x4b480, 213, 0, 0),
    RENDER_SUBMESHES: (0x4c1f0, 239, 4, 0),
    ORIENTATION: (0x48990, 657, 8, 0),
    COLLECT: (0x48e70, 1531, 100, 0),
    CULL: (0x49470, 2557, 112, 0),
    SPAN_TABLE: (0x475c0, 2377, 196, 5),
}


def render_frame(symbol, size, instructions, operations, addresses):
    camera = addresses['_g_lisaCamera']
    if symbol == RENDER_SCENE:
        clip = addresses['_g_menuRasterContext'] + 16
        left = addresses['_g_lisaRasterClipLeftFixed']
        prologue = [
            ('push', 'ebx'), ('mov', f'eax, dword ptr [{clip:#x}]'), ('shl', 'eax, 8'),
            ('push', 'esi'), ('push', 'edi'), ('mov', f'dword ptr [{left:#x}], eax'),
            ('push', 'ebp'), ('mov', f'eax, dword ptr [{clip + 4:#x}]'),
        ]
        epilogue = [('pop', 'ebp'), ('pop', 'edi'), ('pop', 'esi'), ('pop', 'ebx'), ('ret', '')]
        return_count, locals_count = 1, 0
    elif symbol == RENDER_SUBMESHES:
        cursor = addresses['_g_lisaSceneCommandCursor']
        prologue = [
            ('sub', 'esp, 4'), ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'), ('push', 'ebp'),
        ]
        epilogue = [
            ('pop', 'ebp'), ('pop', 'edi'), ('mov', 'dword ptr [edx + 0x68], eax'),
            ('mov', f'eax, dword ptr [{cursor:#x}]'), ('pop', 'esi'), ('pop', 'ebx'), ('nop', ''),
            ('mov', 'dword ptr [eax], 0'), ('xor', 'eax, eax'), ('add', 'esp, 4'), ('ret', ''),
        ]
        return_count, locals_count = 1, 1
    else:
        prologue = [('mov', f'edx, dword ptr [{camera:#x}]')]
        epilogue = [
            ('xor', 'eax, eax'), ('mov', 'dword ptr [edx + 0x68], eax'),
            ('mov', 'dword ptr [edx + 0x6c], eax'), ('ret', ''),
        ]
        return_count, locals_count = 3, 0
    exits = [i + 1 for i, operation in enumerate(operations) if operation == ('ret', '')]
    if (operations[:len(prologue)] != prologue or len(exits) != return_count or
            exits[-1] != len(operations) or
            any(operations[end - len(epilogue):end] != epilogue for end in exits)):
        raise ValueError('Original scene rendering frame instructions differ: ' + symbol)
    if symbol == SELECT_HANDLERS:
        return (0, size, 0, 0, 0)
    last = instructions[len(prologue) - 1]
    prologue_size = last.address + last.size - instructions[0].address
    return (0, size, locals_count, 0, prologue_size | (4 << 8) | (1 << 12))


def original_frame(symbol, code, va, addresses):
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va))
    operations = [(i.mnemonic, i.op_str) for i in instructions]
    _, size, locals_size, arguments = REGIONS[symbol]
    if len(code) != size or sum(i.size for i in instructions) != size:
        raise ValueError('Incomplete scene rendering instructions: ' + symbol)
    if symbol in (RENDER_SCENE, SELECT_HANDLERS, RENDER_SUBMESHES):
        return render_frame(symbol, size, instructions, operations, addresses)
    camera = addresses['_g_lisaCamera']
    orientation = addresses['_g_lisaSceneOrientationMask']
    matrix = addresses['_g_lisaSceneTranslationMatrix']
    local_operand = '8' if locals_size == 8 else f'{locals_size:#x}'
    epilogue = [
        ('pop', 'ebp'), ('pop', 'edi'), ('pop', 'esi'), ('pop', 'ebx'),
        ('add', f'esp, {local_operand}'), ('ret', ''),
    ]
    if symbol == SPAN_TABLE:
        prologue = [
            ('sub', f'esp, {local_operand}'), ('push', 'ebx'), ('push', 'esi'),
            ('push', 'edi'), ('push', 'ebp'),
        ]
        return_count = 1
    elif symbol in (ORIENTATION, COLLECT, CULL):
        register = 'ebx' if symbol == CULL else 'esi'
        prologue = [
            ('sub', f'esp, {local_operand}'), ('push', 'ebx'), ('push', 'esi'),
            ('push', 'edi'), ('mov', f'{register}, dword ptr [{camera:#x}]'), ('push', 'ebp'),
        ]
        if symbol == ORIENTATION:
            epilogue.insert(2, ('fstp', 'qword ptr [esi + 0x28]'))
        return_count = 1
    elif symbol == PERSPECTIVE:
        prologue = [
            ('sub', 'esp, 0x34'), ('mov', f'ecx, dword ptr [{camera:#x}]'), ('fldz', ''),
            ('fcomp', 'qword ptr [ecx + 0x30]'), ('push', 'ebx'), ('add', 'ecx, 0x30'),
            ('mov', f'dword ptr [{orientation:#x}], 0'), ('push', 'esi'), ('push', 'edi'),
            ('fnstsw', 'ax'), ('push', 'ebp'),
        ]
        return_count = 2
    elif symbol == PANORAMA:
        prologue = [
            ('sub', 'esp, 0x34'), ('mov', f'edx, dword ptr [{camera:#x}]'), ('push', 'ebx'),
            ('mov', 'eax, dword ptr [edx + 0x88]'), ('shl', 'eax, 2'), ('push', 'esi'),
            ('push', 'edi'), ('xor', 'esi, esi'), ('push', 'ebp'),
            ('mov', 'dword ptr [edx + 0x5c], esi'),
        ]
        return_count = 1
    else:
        prologue = [
            ('sub', 'esp, 0x5c'), ('push', 'ebx'), ('push', 'esi'),
            ('mov', 'esi, dword ptr [esp + 0x70]'), ('push', 'edi'), ('push', 'ebp'),
            ('mov', f'edi, dword ptr [{matrix + 8:#x}]'),
        ]
        return_count = 1
    exits = [i + 1 for i, operation in enumerate(operations) if operation == ('ret', '')]
    if (operations[:len(prologue)] != prologue or len(exits) != return_count or
            exits[-1] != len(operations) or
            any(operations[end - len(epilogue):end] != epilogue for end in exits)):
        raise ValueError('Original scene transform frame instructions differ: ' + symbol)
    last = instructions[len(prologue) - 1]
    end = last.address + last.size - va
    return (0, size, locals_size // 4, arguments, end | (4 << 8) | (1 << 12))


def bind_frames(data, frames):
    if set(frames) != set(REGIONS):
        raise ValueError('Scene frame binding requires all complete bodies')
    for symbol, (_, size, _, arguments) in REGIONS.items():
        data = bind_compiler_frame(data, symbol, (0, size, 0, arguments, 0), frames[symbol])
    return data


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    frames = {}
    for symbol, (rva, size, _, _) in REGIONS.items():
        code = image.get_data(rva, size)
        body, refs = coff.function(symbol)
        if compare_function(code, body, base + rva, refs, addresses)['state'] != 'relocation_match':
            raise ValueError('Scene FPO requires complete matching body: ' + symbol)
        frame = original_frame(symbol, code, base + rva, addresses)
        if [r for r in records if rva <= r[0] < rva + size] != [(rva, *frame[1:])]:
            raise ValueError('Original scene FPO fields differ: ' + symbol)
        frames[symbol] = frame
    bind_frames(coff.data, frames)
    return frames
