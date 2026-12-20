"""Verify native adaptive polygon emitters and their linker FPO records."""
import struct

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

from matching_core import compare_function
from windows_debug import FPO, bind_compiler_frame, debug_overlay

SOURCE = 'decomp/src/lisa3d.c'
AFFINE = '_Lisa_EmitAdaptiveTexturedBatch'
SLOT21 = '_Lisa_EmitDefaultExtendedTexturedBatch'
EMITTERS = {
    SLOT21: (0x4d550, 1617),
    AFFINE: (0x4dc60, 1352),
    '_Lisa_EmitAdaptivePerspectiveBatch': (0x4e1b0, 1869),
    '_Lisa_EmitAdaptiveExtendedPerspectiveBatch': (0x4e900, 1902),
}
BLEND = '_g_lisaSceneDepthBlendStep'
BLEND_RVA = 0x7aea0


def original_frame(code, va, vertices, polygon, remaining, *, affine_cache=None, slot21=False):
    decode = Cs(CS_ARCH_X86, CS_MODE_32)
    instructions = list(decode.disasm(code, va))
    local_size = 44 if affine_cache is not None else 52
    saves = [('push', register) for register in ('ebx', 'esi', 'edi')]
    prologue = [('sub', f'esp, {local_size:#x}')]
    if affine_cache is not None:
        prologue += [('mov', f'ecx, dword ptr [{polygon:#x}]'), *saves,
                     ('mov', f'esi, dword ptr [{vertices:#x}]'), ('push', 'ebp'),
                     ('mov', f'dword ptr [{affine_cache:#x}], esi')]
    else:
        prologue += [*saves, ('mov', f'ebx, dword ptr [{vertices:#x}]'), ('push', 'ebp'),
                     ('mov', f'edi, dword ptr [{polygon:#x}]')]
    epilogue = [
        ('pop', 'ebp'), ('pop', 'edi'), ('pop', 'esi'), ('pop', 'ebx'),
        ('add', f'esp, {local_size:#x}'), ('ret', ''),
    ]
    if not slot21:
        epilogue = [('mov', f'eax, dword ptr [{remaining:#x}]'), ('pop', 'ebp'), ('inc', 'eax'),
                    ('pop', 'edi'), ('pop', 'esi'), ('mov', f'dword ptr [{remaining:#x}], eax'),
                    *epilogue[-3:]]
    ops = [(i.mnemonic, i.op_str) for i in instructions]
    exits = [i + 1 for i, op in enumerate(ops) if op[0] == 'ret']
    if (ops[:len(prologue)] != prologue or len(exits) != (1 if slot21 else 2) or
            exits[-1] != len(ops) or
            any(ops[end-len(epilogue):end] != epilogue for end in exits)):
        raise ValueError('Polygon emitter frame instructions differ')
    end = instructions[len(prologue) - 1]
    prologue_bytes = end.address + end.size - va
    return (0, len(code), local_size // 4, 0, prologue_bytes | (4 << 8) | (1 << 12))


def bind_frames(data, frames):
    if set(frames) != set(EMITTERS):
        raise ValueError('Adaptive polygon FPO entries differ')
    for symbol, (_, size) in EMITTERS.items():
        data = bind_compiler_frame(data, symbol, (0, size, 0, 0, 0), frames[symbol])
    return data


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    blend = struct.pack('<f', 1 / 240)
    cells = [s for s in coff.symbols.values() if s['name'] == BLEND and s['section'] > 0]
    if (addresses.get(BLEND) != base + BLEND_RVA or image.get_data(BLEND_RVA, 4) != blend or
            len(cells) != 1):
        raise ValueError('Original adaptive depth blend correspondence differs')
    [cell] = cells
    section = coff.sections[cell['section'] - 1]
    offset = cell['value']
    if section['data'][offset:offset + 4] != blend or any(
            offset - 3 <= at < offset + 4 for at, _, _ in section['relocations']):
        raise ValueError('Compiled adaptive depth blend factor differs')
    auth_frames = list(FPO.iter_unpack(debug_overlay(original)[2]))
    frames = {}
    for symbol, (rva, size) in EMITTERS.items():
        code = image.get_data(rva, size)
        body, refs = coff.function(symbol)
        result = compare_function(code, body, base + rva, refs, addresses)
        if result['state'] != 'relocation_match':
            raise ValueError('Adaptive polygon FPO requires complete matching body: ' + symbol)
        frame = original_frame(code, base + rva, addresses['_g_lisaSceneVertices'],
                               addresses['_g_lisaScenePolygon'],
                               addresses['_g_lisaScenePolygonsRemaining'],
                               affine_cache=addresses['_g_lisaAdaptiveBatchCachedVertices']
                               if symbol == AFFINE else None, slot21=symbol == SLOT21)
        actual = [r for r in auth_frames if rva <= r[0] < rva + size]
        if actual != [(rva, *frame[1:])]:
            raise ValueError('Original adaptive polygon FPO fields differ: ' + symbol)
        frames[symbol] = frame
    bind_frames(coff.data, frames)
    return frames
