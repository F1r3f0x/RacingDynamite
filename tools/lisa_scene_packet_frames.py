"""Verify native frames of the complete LISA scene packet and batch handlers."""

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

from matching_core import compare_function
from windows_debug import FPO, bind_compiler_frame, debug_overlay

REGIONS = {
    '_Lisa_EmitPointPacket': (0x4b5e0, 165, 12),
    '_Lisa_EmitZeroTailLinePacket': (0x4b690, 210, 16),
    '_Lisa_EmitIndexedTriangle48': (0x4b770, 513, 20),
    '_Lisa_EmitIndexedTriangle56': (0x4b980, 527, 20),
    '_Lisa_EmitDefaultTexturedBatch': (0x4c2e0, 815, 44),
    '_Lisa_EmitMipTexturedBatch': (0x4c610, 1160, 44),
    '_Lisa_EmitDepthBlendTriangle': (0x4cb20, 989, 44),
    '_Lisa_EmitShadowTriangle': (0x4cf00, 492, 20),
    '_Lisa_EmitShadedBillboard': (0x4d0f0, 318, 36),
    '_Lisa_EmitLookupBillboard': (0x4d230, 355, 36),
    '_Lisa_EmitLinePacket': (0x4d3a0, 203, 16),
    '_Lisa_EmitPayloadLinePacket': (0x4d470, 209, 24),
    '_Lisa_EmitShadedPointPacket': (0x4dbb0, 162, 12),
}
BILLBOARDS = frozenset({'_Lisa_EmitShadedBillboard', '_Lisa_EmitLookupBillboard'})
SHADOW = '_Lisa_EmitShadowTriangle'
INDEXED = frozenset({'_Lisa_EmitIndexedTriangle48', '_Lisa_EmitIndexedTriangle56'})
DEFAULT_BATCH = '_Lisa_EmitDefaultTexturedBatch'
MIP_BATCH = '_Lisa_EmitMipTexturedBatch'
BLEND = '_Lisa_EmitDepthBlendTriangle'
BATCHES = frozenset({DEFAULT_BATCH, MIP_BATCH})
CACHED = {DEFAULT_BATCH: '_g_lisaDefaultCachedVertices', MIP_BATCH: '_g_lisaMipBatchCachedVertices'}
ARGUMENTS = {BLEND: 2}
EXTENDED_FRAMES = {DEFAULT_BATCH: (4, 25), MIP_BATCH: (6, 25), BLEND: (9, 14)}


def original_frame(symbol, code, va, polygon, vertices, *, cached_vertices=None, remaining=None):
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va))
    operations = [(i.mnemonic, i.op_str) for i in instructions]
    _, size, stride = REGIONS[symbol]
    local_words = 0
    if symbol in BATCHES:
        if not isinstance(cached_vertices, int) or not isinstance(remaining, int):
            raise ValueError('Batch frame requires original cache and remaining-count addresses')
        if symbol == DEFAULT_BATCH:
            prologue = [('sub', 'esp, 0x10'), ('mov', f'edx, dword ptr [{vertices:#x}]'),
                        ('mov', f'ecx, dword ptr [{polygon:#x}]'),
                        ('mov', f'dword ptr [{cached_vertices:#x}], edx'),
                        ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'), ('push', 'ebp')]
            local_words, local_bytes = 4, '0x10'
        else:
            prologue = [('sub', 'esp, 0x18'), ('mov', f'ecx, dword ptr [{polygon:#x}]'),
                        ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'),
                        ('mov', f'esi, dword ptr [{vertices:#x}]'), ('push', 'ebp'),
                        ('mov', f'dword ptr [{cached_vertices:#x}], esi')]
            local_words, local_bytes = 6, '0x18'
        entry = prologue
        epilogue = [('mov', f'eax, dword ptr [{remaining:#x}]'), ('pop', 'ebp'),
                    ('inc', 'eax'), ('pop', 'edi'), ('pop', 'esi'),
                    ('mov', f'dword ptr [{remaining:#x}], eax'), ('pop', 'ebx'),
                    ('add', 'esp, ' + local_bytes), ('ret', '')]
    elif symbol == BLEND:
        prologue = [('sub', 'esp, 0x24'), ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'),
                    ('mov', f'esi, dword ptr [{polygon:#x}]'), ('push', 'ebp'), ('nop', '')]
        entry = prologue
        local_words = 9
        epilogue = [('add', f'esi, {stride:#x}'), ('pop', 'ebp'), ('pop', 'edi'),
                    ('mov', f'dword ptr [{polygon:#x}], esi'), ('pop', 'esi'), ('pop', 'ebx'),
                    ('add', 'esp, 0x24'), ('ret', '')]
    elif symbol == SHADOW or symbol in INDEXED:
        if symbol in INDEXED:
            prologue = [('sub', 'esp, 0x14'), ('push', 'ebx'), ('push', 'esi'),
                        ('push', 'edi'), ('push', 'ebp')]
            entry = prologue + [('mov', f'ebp, dword ptr [{polygon:#x}]'),
                                ('mov', 'eax, dword ptr [ebp + 4]'),
                                ('lea', 'ecx, [eax + eax*2]'),
                                ('mov', 'eax, dword ptr [ebp + 8]'),
                                ('mov', f'ebx, dword ptr [{vertices:#x}]')]
            local_words, local_bytes = 5, '0x14'
        else:
            prologue = [
                ('sub', 'esp, 0xc'), ('mov', f'eax, dword ptr [{polygon:#x}]'),
                ('push', 'ebx'), ('mov', 'ecx, dword ptr [eax + 4]'),
                ('push', 'esi'), ('push', 'edi'), ('push', 'ebp'),
                ('lea', 'esi, [ecx + ecx*2]'),
            ]
            entry = prologue + [('mov', 'ecx, dword ptr [eax + 8]'),
                                ('mov', f'ebp, dword ptr [{vertices:#x}]')]
            local_words, local_bytes = 3, '0xc'
        epilogue = [
            ('mov', f'eax, dword ptr [{polygon:#x}]'), ('pop', 'ebp'),
            ('add', f'eax, {stride:#x}'), ('pop', 'edi'), ('pop', 'esi'),
            ('mov', f'dword ptr [{polygon:#x}], eax'), ('pop', 'ebx'),
            ('add', 'esp, ' + local_bytes), ('ret', ''),
        ]
    elif symbol in BILLBOARDS:
        prologue = [('sub', 'esp, 4'), ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'),
                    ('mov', f'esi, dword ptr [{polygon:#x}]'), ('push', 'ebp')]
        entry = prologue + [('mov', f'ebp, dword ptr [{vertices:#x}]')]
        epilogue = [
            ('add', f'esi, {stride:#x}'), ('pop', 'ebp'), ('pop', 'edi'),
            ('mov', f'dword ptr [{polygon:#x}], esi'), ('pop', 'esi'), ('pop', 'ebx'),
            ('add', 'esp, 4'), ('ret', ''),
        ]
        local_words = 1
    else:
        prologue = [('push', 'ebx'), ('mov', f'edx, dword ptr [{polygon:#x}]'), ('push', 'esi')]
        if stride != 12:
            prologue += [('push', 'edi'), ('push', 'ebp'), ('mov', 'eax, dword ptr [edx + 4]')]
        else:
            prologue += [('mov', f'ebx, dword ptr [{vertices:#x}]'), ('push', 'edi'),
                         ('mov', 'eax, dword ptr [edx + 4]'), ('push', 'ebp')]
        entry = prologue
        epilogue = [
            ('add', f'edx, {stride:#x}'), ('pop', 'ebp'), ('pop', 'edi'),
            ('mov', f'dword ptr [{polygon:#x}], edx'), ('pop', 'esi'), ('pop', 'ebx'), ('ret', ''),
        ]
    exits = [i + 1 for i, op in enumerate(operations) if op == ('ret', '')]
    if (len(code) != size or sum(i.size for i in instructions) != size or
            operations[:len(entry)] != entry or
            len(exits) != (2 if symbol == SHADOW or symbol in INDEXED or
                          symbol in EXTENDED_FRAMES else 1) or
            exits[-1] != len(operations) or
            any(operations[end - len(epilogue):end] != epilogue for end in exits)):
        raise ValueError('Original scene packet frame instructions differ: ' + symbol)
    last = instructions[len(prologue) - 1]
    end = last.address + last.size - va
    return (0, len(code), local_words, ARGUMENTS.get(symbol, 0), end | (4 << 8) | (1 << 12))


def bind_frames(data, frames):
    if set(frames) != set(REGIONS):
        raise ValueError('Scene packet frame binding requires every complete body')
    for symbol, (_, size, _) in REGIONS.items():
        if symbol in EXTENDED_FRAMES:
            locals_count, prologue = EXTENDED_FRAMES[symbol]
            if frames[symbol] != (0, size, locals_count, ARGUMENTS.get(symbol, 0), prologue | 0x1400):
                raise ValueError('Batch/blend frame differs from the checked native layout')
        if symbol in INDEXED and frames[symbol] != (0, size, 5, 0, 7 | (4 << 8) | (1 << 12)):
            raise ValueError('Indexed frame differs from the checked native layout')
        if symbol == SHADOW and frames[symbol] != (0, size, 3, 0, 18 | (4 << 8) | (1 << 12)):
            raise ValueError('Shadow frame differs from the checked native layout')
        if symbol in BILLBOARDS and frames[symbol] != (0, size, 1, 0, 13 | (4 << 8) | (1 << 12)):
            raise ValueError('Billboard frame differs from the checked native layout')
        data = bind_compiler_frame(data, symbol, (0, size, 0, ARGUMENTS.get(symbol, 0), 0), frames[symbol])
    return data


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    frames = {}
    for symbol, (rva, size, _) in REGIONS.items():
        code = image.get_data(rva, size)
        body, refs = coff.function(symbol)
        if compare_function(code, body, base + rva, refs, addresses)['state'] != 'relocation_match':
            raise ValueError('Scene packet FPO requires complete matching body: ' + symbol)
        frame = original_frame(symbol, code, base + rva, addresses['_g_lisaScenePolygon'],
                               addresses['_g_lisaSceneVertices'],
                               cached_vertices=addresses.get(CACHED.get(symbol)),
                               remaining=addresses.get('_g_lisaScenePolygonsRemaining'))
        if [r for r in records if rva <= r[0] < rva + size] != [(rva, *frame[1:])]:
            raise ValueError('Original scene packet FPO fields differ: ' + symbol)
        frames[symbol] = frame
    bind_frames(coff.data, frames)
    return frames
