"""Whole native particle/effect producers and instruction-derived frames."""
from pathlib import Path

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

from matching_core import compare_function
from race_setup_frames import Routine
from windows_debug import FPO, bind_compiler_frame, debug_overlay

SOURCE = 'decomp/src/race.c'
INTEGER, FLOATING, BILLBOARD = ('_Race_UpdateSpriteParticleType1', '_Race_UpdateSpriteParticleType4', '_Race_UpdateMeshParticleType8')
DOPPLER, QUAD, ELIMINATION = ('_Race_UpdateDynamicSourceVolumes', '_Race_UpdateSnapshotQuadParticleType9', '_Race_SpawnEliminationParticles')
ATTACHED, BURST, SURFACE = ('_Race_UpdateAttachedSpriteParticleType11', '_Race_PlayAttachedBurstVoice', '_Race_UpdateSurfaceVoice')
CONFIG, VISUAL, PERIODIC = ('_Race_InitVehicleConfigs', '_Race_UpdateVehicleVisualEffects', '_Race_SpawnPeriodicExhaustParticles')
RESOLUTION = '_Race_ConfigureScreenResolution'
COUNT_VA = 0x563cf0  # Authenticated g_raceDopplerCount563CF0 operand.
ACTIVE_VEHICLE_VA = 0x5285c0  # Authenticated g_ActiveVehicleIndex operand.
NUM_RACERS_VA = 0x6192f0  # Authenticated live race-count operand.
SAVED = ('ebx', 'esi', 'edi', 'ebp')
REGIONS = {
    INTEGER: Routine(SOURCE, 0x2e2e0, 703, 0, 2, SAVED, 10),
    FLOATING: Routine(SOURCE, 0x2e5a0, 695, 1, 2, SAVED, 17),
    BILLBOARD: Routine(SOURCE, 0x2ea60, 767, 5, 2, SAVED, 7),
    DOPPLER: Routine(SOURCE, 0x2aa00, 681, 6, 0, SAVED, 22),
    QUAD: Routine(SOURCE, 0x31d00, 831, 18, 2, SAVED, 12),
    ELIMINATION: Routine(SOURCE, 0x44890, 898, 1, 1, SAVED, 23),
    ATTACHED: Routine(SOURCE, 0x32bb0, 880, 7, 2, SAVED, 12),
    BURST: Routine(SOURCE, 0x43320, 790, 1, 0, SAVED, 15),
    SURFACE: Routine(SOURCE, 0x44fa0, 790, 1, 0, SAVED, 15),
    CONFIG: Routine(SOURCE, 0x1e740, 589, 1, 0, SAVED, 18),
    VISUAL: Routine(SOURCE, 0x35350, 885, 2, 0, SAVED[:3], 13),
    PERIODIC: Routine(SOURCE, 0x44450, 1073, 0, 0, ('ebx', 'edi', 'ebp'), 15),
    RESOLUTION: Routine(SOURCE, 0x3dea0, 1021, 1, 0, SAVED, 15),
}


def require_scope(objects, expected):
    active = SOURCE in objects
    if active and any((SOURCE, name) not in expected for name in REGIONS):
        raise ValueError('Particle frames require every complete source function')
    return active


def frame_fields(name):
    r = REGIONS[name]
    return (0, r.size, r.locals, r.arguments,
            r.prologue | len(r.saved) << 8 | int('ebp' in r.saved) << 12)


def original_frame(name, code, va):
    r = REGIONS[name]
    ins = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va))
    ops = [(i.mnemonic, i.op_str) for i in ins]
    if name == INTEGER:
        entry = [('push', 'ebx'), ('push', 'esi'), ('push', 'edi'),
                 ('xor', 'ebx, ebx'), ('mov', 'edi, dword ptr [esp + 0x10]'), ('push', 'ebp')]
        tail = [('pop', reg) for reg in reversed(SAVED)] + [('ret', '')]
    elif name == FLOATING:
        entry = [('sub', 'esp, 4'), ('xor', 'ecx, ecx'), ('push', 'ebx'),
                 ('push', 'esi'), ('mov', 'esi, dword ptr [esp + 0x10]'),
                 ('push', 'edi'), ('mov', 'edi, dword ptr [esp + 0x18]'), ('push', 'ebp')]
        tail = [('pop', reg) for reg in reversed(SAVED)] + [('add', 'esp, 4'), ('ret', '')]
    elif name == BILLBOARD:
        entry = [('sub', 'esp, 0x14'), *(('push', reg) for reg in SAVED)]
        tail = [('pop', 'ebp'), ('mov', 'dword ptr [edi + 0x24], esi'),
                ('pop', 'edi'), ('pop', 'esi'), ('pop', 'ebx'), ('add', 'esp, 0x14'), ('ret', '')]
    elif name == DOPPLER:
        entry = [('sub', 'esp, 0x18'), ('mov', f'eax, dword ptr [{COUNT_VA:#x}]'),
                 ('test', 'eax, eax'), ('mov', 'dword ptr [esp + 0x14], 0'),
                 *(('push', reg) for reg in SAVED)]
        tail = [('pop', reg) for reg in reversed(SAVED)] + [('add', 'esp, 0x18'), ('ret', '')]
    elif name == QUAD:
        entry = [('sub', 'esp, 0x48'), ('push', 'ebx'), ('push', 'esi'),
                 ('mov', 'esi, dword ptr [esp + 0x54]'), ('push', 'edi'), ('push', 'ebp'), ('nop', '')]
        tail = [('mov', 'eax, dword ptr [esp + 0x10]'), ('mov', 'dword ptr [esi + 0x50], ebx'),
                ('pop', 'ebp'), ('mov', 'dword ptr [esi + 0x48], eax'), ('pop', 'edi'),
                ('pop', 'esi'), ('pop', 'ebx'), ('add', 'esp, 0x48'), ('ret', '')]
    elif name == ELIMINATION:
        entry = [('mov', 'eax, dword ptr [esp + 4]'), ('sub', 'esp, 4'),
                 ('mov', 'ecx, eax'), ('shl', 'ecx, 8'), ('push', 'ebx'), ('push', 'esi'),
                 ('add', 'ecx, eax'), ('push', 'edi'), ('xor', 'ebx, ebx'), ('push', 'ebp'),
                 ('lea', 'edx, [ecx + ecx*8]')]
        tail = [('pop', reg) for reg in reversed(SAVED)] + [('add', 'esp, 4'), ('ret', '')]
    elif name == ATTACHED:
        entry = [('sub', 'esp, 0x1c'), ('push', 'ebx'), ('push', 'esi'),
                 ('mov', 'ebx, dword ptr [esp + 0x28]'), ('push', 'edi'), ('push', 'ebp'), ('nop', '')]
        tail = [('mov', 'eax, dword ptr [esp + 0x10]'), ('mov', 'ecx, dword ptr [esp + 0x18]'),
                ('pop', 'ebp'), ('mov', 'dword ptr [ebx + 8], eax'), ('mov', 'dword ptr [ebx + 0xc], edi'),
                ('mov', 'dword ptr [ebx + 0x10], esi'), ('pop', 'edi'),
                ('mov', 'dword ptr [ebx + 0x20], ecx'), ('pop', 'esi'), ('pop', 'ebx'),
                ('add', 'esp, 0x1c'), ('ret', '')]
    elif name in (BURST, SURFACE):
        entry = [('sub', 'esp, 4'), ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'),
                 ('mov', f'esi, dword ptr [{ACTIVE_VEHICLE_VA:#x}]'), ('push', 'ebp'), ('mov', 'eax, esi')]
        tail = [('pop', reg) for reg in reversed(SAVED)] + [('add', 'esp, 4'), ('ret', '')]
    elif name == CONFIG:
        entry = [('sub', 'esp, 4'), ('mov', f'eax, dword ptr [{NUM_RACERS_VA:#x}]'),
                 ('push', 'ebx'), ('lea', 'ecx, [eax + eax*4]'), ('push', 'esi'),
                 ('push', 'edi'), ('push', 'ebp'), ('lea', 'eax, [ecx + ecx*4]')]
        # All six binary64 camera resets retain their interleaved high/low stores.
        tail = [('xor', 'eax, eax'), ('mov', 'ecx, 0x40d90000'),
                ('mov', 'dword ptr [0x5532c0], eax'), ('mov', 'dword ptr [0x5532b8], eax'),
                ('mov', 'dword ptr [0x5532c4], ecx'), ('mov', 'dword ptr [0x5532bc], eax'),
                ('mov', 'dword ptr [0x553288], eax'), ('mov', 'dword ptr [0x6192f8], eax'),
                ('mov', 'dword ptr [0x55328c], ecx'), ('mov', 'dword ptr [0x6192fc], eax'),
                ('pop', 'ebp'), ('mov', 'dword ptr [0x619318], eax'), ('pop', 'edi'),
                ('mov', 'dword ptr [0x61931c], eax'), ('pop', 'esi'),
                ('mov', 'dword ptr [0x619308], eax'), ('pop', 'ebx'),
                ('mov', 'dword ptr [0x61930c], eax'), ('add', 'esp, 4'),
                ('mov', 'dword ptr [0x5532b0], eax'), ('ret', '')]
    elif name == VISUAL:
        entry = [('sub', 'esp, 8'), ('mov', f'eax, dword ptr [{NUM_RACERS_VA:#x}]'),
                 ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'), ('xor', 'esi, esi')]
        tail = [('pop', reg) for reg in reversed(r.saved)] + [('add', 'esp, 8'), ('ret', '')]
    elif name == PERIODIC:
        entry = [('fld', 'qword ptr [0x5285d8]'), ('fld', 'qword ptr [0x47abb0]'),
                 *(('push', reg) for reg in r.saved)]
        tail = [('pop', reg) for reg in reversed(r.saved)] + [('ret', '')]
    else:
        entry = [('sub', 'esp, 4'), ('mov', 'eax, dword ptr [0x552fc0]'),
                 ('test', 'eax, eax'), ('nop', ''), *(('push', reg) for reg in SAVED)]
        tail = [('pop', reg) for reg in reversed(SAVED)] + [('add', 'esp, 4'), ('ret', '')]
    exits = [i+1 for i, op in enumerate(ops) if op == ('ret', '')]
    expected_ends = ([715, 790] if name == SURFACE else
                     [106, 413, 722, 1021] if name == RESOLUTION else [r.size])
    if (len(code) != r.size or sum(i.size for i in ins) != r.size or
            ops[:len(entry)] != entry or
            any(ops[end-len(tail):end] != tail for end in exits) or
            [ins[end-1].address+ins[end-1].size-va for end in exits] != expected_ends or
            ins[len(entry)-1].address + ins[len(entry)-1].size - va != r.prologue):
        raise ValueError('Particle entry/every-exit frame instructions differ: ' + name)
    return frame_fields(name)


def bind_frames(raw, frames):
    if set(frames) != set(REGIONS):
        raise ValueError('Particle binding requires every qualified frame')
    for name, r in REGIONS.items():
        if tuple(frames[name]) != frame_fields(name):
            raise ValueError('Particle frame differs from its qualified layout')
        raw = bind_compiler_frame(raw, name, (0, r.size, 0, r.arguments, 0), frames[name])
    return raw


def verify_source(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    rows = list(FPO.iter_unpack(debug_overlay(original)[2]))
    result = {}
    for name, r in REGIONS.items():
        va = image.OPTIONAL_HEADER.ImageBase + r.rva
        code = image.get_data(r.rva, r.size)
        body, refs = coff.function(name)
        if compare_function(code, body, va, refs, addresses)['state'] != 'relocation_match':
            raise ValueError('Particle frame requires its complete matching body: ' + name)
        fields = original_frame(name, code, va)
        if [x for x in rows if x[0] < r.rva+r.size and r.rva < x[0]+x[1]] != [(r.rva, *fields[1:])]:
            raise ValueError('Original particle FPO fields differ')
        result[name] = fields
    bind_frames(coff.data, result)
    return result


def verify_linked(original, linked, symbols):
    image = pefile.PE(data=linked)
    native = pefile.PE(data=original, fast_load=True)
    rows = list(FPO.iter_unpack(debug_overlay(linked)[2]))
    native_rows = list(FPO.iter_unpack(debug_overlay(original)[2]))
    result = {}
    for name, r in REGIONS.items():
        row = symbols.get(name)
        if not row or not row['function'] or row['owner'] != Path(SOURCE).stem+'.obj':
            raise ValueError('Missing linked particle source owner')
        fields = original_frame(name, native.get_data(r.rva, r.size), native.OPTIONAL_HEADER.ImageBase+r.rva)
        if [x for x in native_rows if x[0] < r.rva+r.size and r.rva < x[0]+x[1]] != [(r.rva, *fields[1:])]:
            raise ValueError('Original particle FPO fields differ')
        rva = row['address']-image.OPTIONAL_HEADER.ImageBase
        if [x for x in rows if x[0] < rva+r.size and rva < x[0]+x[1]] != [(rva, *fields[1:])]:
            raise ValueError('Linked particle frame differs')
        result[name] = dict(original_rva=r.rva, linked_rva=rva, bytes=r.size)
    return result
