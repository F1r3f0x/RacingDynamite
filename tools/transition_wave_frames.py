"""Verify native wave and HUD numeric data and the manual race frames."""

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

from matching_core import compare_function
from windows_debug import (FPO, bind_compiler_frame, compiler_frame_offset, debug_overlay,
                           verify_linked_c_successor)

MENU_COEFFICIENTS = ('_g_menuWaveCoefficients', 0x79148, 6 * 8)
RACE_COEFFICIENTS = ('_g_raceWaveCoefficients', 0x7a608, 5 * 8)
INTRO_CAMERA_COEFFICIENTS = ('_g_raceIntroCameraCoefficients', 0x7a7b0, 4 * 8)
VEHICLE_CAMERA_COEFFICIENTS = ('_g_raceCameraFinishDelay', 0x7aab8, 3 * 8)
SMOOTHING_COEFFICIENTS = ('_g_raceSmoothingTimeScale', 0x7ac30, 7 * 8)
GEAR_COEFFICIENTS = ('_g_raceGearSpeedScale', 0x7ac68, 4 * 8)
GEAR_FIELDS = tuple(('_g_raceGear' + name, index * 8) for index, name in enumerate(
    ('SpeedScale', 'AngleLow', 'AngleMiddle', 'AngleHigh')))
SMOOTHING_FIELDS = tuple(('_g_raceSmoothing' + name, index * 8) for index, name in enumerate(
    ('TimeScale', 'Response', 'Blend', 'Base', 'Numerator', 'Zero', 'Half')))
CAMERA_TABLES = (('_g_carSpeedThresholds492418', 0x92418, 96),
                 ('_g_carSpeedScales492478', 0x92478, 96),
                 ('_g_carCameraDivisors4924D8', 0x924d8, 48))
WARNING_ANGLES = ('_g_raceWrongWayAngles', 0x7a888, 4 * 8)
RACE_SOURCE = 'decomp/src/race.c'
RACE_SYMBOL = '_Race_DrawTransitionWave'
RACE_RVA = 0x38210
RACE_SIZE = 413
LAP_SYMBOL = '_Race_UpdateLapTimes'
NOTIFY_ADD = '_Race_AddNotification'
NOTIFY_DRAW = '_Race_DrawNotifications'
MIRROR = '_Race_MirrorViewportH'
WARNING = '_Race_UpdateWrongWayWarning'
LEADER = '_Race_UpdateLeader'
INTRO_CAMERA = '_Race_UpdateIntroCamera'
PALETTE_FADE = '_Race_FadePalette'
VEHICLE_CAMERA = '_Race_UpdateVehicleCamera'
SMOOTHING = '_Race_UpdateCameraSmoothing'
GEAR = '_Race_SelectAutomaticGear'
CONFIRM = '_Race_DrawConfirmDialog'
RACE_REGIONS = {
    RACE_SYMBOL: (RACE_RVA, RACE_SIZE, 1),
    LAP_SYMBOL: (0x410c0, 166, 0),
    NOTIFY_ADD: (0x41170, 152, 4),
    WARNING: (0x3edf0, 311, 3),
    LEADER: (0x38050, 303, 0),
    INTRO_CAMERA: (0x3d410, 297, 0),
    PALETTE_FADE: (0x45f20, 278, 7),
    VEHICLE_CAMERA: (0x42d70, 322, 1),
    SMOOTHING: (0x44c20, 499, 1),
    GEAR: (0x44e20, 378, 1),
    CONFIRM: (0x38880, 466, 0),
}
SAVED = ('ebx', 'esi', 'edi', 'ebp')
READ_ONLY_DATA = 0x40000040
SECTION_FLAGS = 0xe0000060


def readonly_span(image, rva, size):
    section = image.get_section_by_rva(rva)
    data = image.get_data(rva, size)
    if (section is None or section.Characteristics & SECTION_FLAGS != READ_ONLY_DATA or
            rva + size > section.VirtualAddress + section.SizeOfRawData or len(data) != size):
        raise ValueError('Transition-wave coefficients require file-backed read-only data')
    return data


def verify_coefficients(coff, image, addresses, region):
    symbol, rva, size = region
    base = image.OPTIONAL_HEADER.ImageBase
    if addresses.get(symbol) != base + rva:
        raise ValueError('Original transition-wave coefficient address differs: ' + symbol)
    definitions = [s for s in coff.symbols.values() if s['name'] == symbol and s['section'] > 0]
    if len(definitions) != 1:
        raise ValueError('Transition wave requires one compiled coefficient definition: ' + symbol)
    [definition] = definitions
    output = coff.sections[definition['section'] - 1]
    start = definition['value']
    end = start + size
    if (output['flags'] & SECTION_FLAGS != READ_ONLY_DATA or
            output['data'][start:end] != readonly_span(image, rva, size) or
            any(start - 3 <= at < end for at, _, _ in output['relocations'])):
        raise ValueError('Compiled transition-wave coefficient span differs: ' + symbol)


def camera_table_span(image, rva, size):
    section = image.get_section_by_rva(rva)
    data = image.get_data(rva, size)
    if (section is None or section.Characteristics & SECTION_FLAGS != 0xc0000040 or
            rva + size > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData)
            or len(data) != size):
        raise ValueError('Camera tables require initialized writable non-code data')
    image.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_BASERELOC']])
    if any(entry.type and rva - 3 <= entry.rva < rva + size
           for block in getattr(image, 'DIRECTORY_ENTRY_BASERELOC', []) for entry in block.entries):
        raise ValueError('Camera numeric table contains a base relocation')
    return data


def verify_camera_tables(coff, image, addresses):
    first = None
    start_rva = CAMERA_TABLES[0][1]
    for name, rva, size in CAMERA_TABLES:
        definitions = [s for s in coff.symbols.values() if s['name'] == name and s['section'] > 0]
        if len(definitions) != 1 or addresses.get(name) != image.OPTIONAL_HEADER.ImageBase + rva:
            raise ValueError('Camera table definition/address differs: ' + name)
        [definition] = definitions
        if first is None:
            first = definition
        section = coff.sections[definition['section'] - 1]
        start, end = definition['value'], definition['value'] + size
        if (definition['section'] != first['section'] or start != first['value'] + rva - start_rva
                or section['flags'] & SECTION_FLAGS != 0xc0000040
                or section['data'][start:end] != camera_table_span(image, rva, size)
                or any(start - 3 <= at < end for at, _, _ in section['relocations'])):
            raise ValueError('Compiled camera table storage differs: ' + name)


def verify_linked_coefficients(original, linked, symbols):
    source = pefile.PE(data=original, fast_load=True)
    candidate = pefile.PE(data=linked, fast_load=True)
    base = candidate.OPTIONAL_HEADER.ImageBase
    placements = {}
    for symbol, rva, size in (MENU_COEFFICIENTS, RACE_COEFFICIENTS, WARNING_ANGLES,
                              INTRO_CAMERA_COEFFICIENTS, VEHICLE_CAMERA_COEFFICIENTS,
                              SMOOTHING_COEFFICIENTS, GEAR_COEFFICIENTS):
        entry = symbols.get(symbol)
        if entry is None or entry['function']:
            raise ValueError('Missing linked transition-wave coefficient data: ' + symbol)
        linked_rva = entry['address'] - base
        if readonly_span(candidate, linked_rva, size) != readonly_span(source, rva, size):
            raise ValueError('Linked transition-wave coefficient span differs: ' + symbol)
        if symbol == VEHICLE_CAMERA_COEFFICIENTS[0]:
            for field, offset in (('_g_raceCameraTimerSentinel', 8), ('_g_raceCameraSpeedLimit', 16)):
                if symbols[field]['function'] or symbols[field]['address'] != entry['address'] + offset:
                    raise ValueError('Linked vehicle camera numeric field differs: ' + field)
        if symbol == SMOOTHING_COEFFICIENTS[0]:
            for field, offset in SMOOTHING_FIELDS:
                if symbols[field]['function'] or symbols[field]['address'] != entry['address'] + offset:
                    raise ValueError('Linked smoothing numeric field differs: ' + field)
        if symbol == GEAR_COEFFICIENTS[0]:
            for field, offset in GEAR_FIELDS:
                if symbols[field]['function'] or symbols[field]['address'] != entry['address'] + offset:
                    raise ValueError('Linked gear numeric field differs: ' + field)
        placements[symbol] = {'original_rva': rva, 'linked_rva': linked_rva, 'bytes': size}
    first = symbols[CAMERA_TABLES[0][0]]['address']
    for symbol, rva, size in CAMERA_TABLES:
        entry = symbols[symbol]
        linked_rva = entry['address'] - base
        if (entry['function'] or entry['owner'] != 'race.obj'
                or entry['address'] - first != rva - CAMERA_TABLES[0][1]
                or camera_table_span(source, rva, size) != camera_table_span(candidate, linked_rva, size)):
            raise ValueError('Linked camera table storage differs: ' + symbol)
        placements[symbol] = {'original_rva': rva, 'linked_rva': linked_rva, 'bytes': size}
    return placements


def bind_race_frames(data, frames):
    if set(frames) != set(RACE_REGIONS):
        raise ValueError('Missing original race frame')
    for symbol, (_, size, arguments) in RACE_REGIONS.items():
        if symbol in (LAP_SYMBOL, NOTIFY_ADD):
            compiler_frame_offset(data, symbol, frames[symbol])
        else:
            data = bind_compiler_frame(data, symbol, (0, size, 0, arguments, 0), frames[symbol])
    return data


def verify_race_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    verify_coefficients(coff, image, addresses, RACE_COEFFICIENTS)
    verify_coefficients(coff, image, addresses, WARNING_ANGLES)
    verify_coefficients(coff, image, addresses, INTRO_CAMERA_COEFFICIENTS)
    verify_coefficients(coff, image, addresses, VEHICLE_CAMERA_COEFFICIENTS)
    verify_coefficients(coff, image, addresses, SMOOTHING_COEFFICIENTS)
    verify_coefficients(coff, image, addresses, GEAR_COEFFICIENTS)
    gear_base = next(s for s in coff.symbols.values()
                     if s['name'] == GEAR_COEFFICIENTS[0] and s['section'] > 0)
    for name, offset in GEAR_FIELDS:
        definitions = [s for s in coff.symbols.values() if s['name'] == name and s['section'] > 0]
        if (addresses.get(name) != image.OPTIONAL_HEADER.ImageBase + GEAR_COEFFICIENTS[1] + offset
                or len(definitions) != 1 or definitions[0]['section'] != gear_base['section']
                or definitions[0]['value'] != gear_base['value'] + offset):
            raise ValueError('Gear numeric field placement differs: ' + name)
    smoothing_base = next(s for s in coff.symbols.values()
                          if s['name'] == SMOOTHING_COEFFICIENTS[0] and s['section'] > 0)
    for name, offset in SMOOTHING_FIELDS:
        definitions = [s for s in coff.symbols.values() if s['name'] == name and s['section'] > 0]
        if (addresses.get(name) != image.OPTIONAL_HEADER.ImageBase + SMOOTHING_COEFFICIENTS[1] + offset
                or len(definitions) != 1 or definitions[0]['section'] != smoothing_base['section']
                or definitions[0]['value'] != smoothing_base['value'] + offset):
            raise ValueError('Smoothing numeric field placement differs: ' + name)
    verify_camera_tables(coff, image, addresses)
    camera_fields = (('_g_raceCameraTimerSentinel', 8), ('_g_raceCameraSpeedLimit', 16))
    camera_base = next(s for s in coff.symbols.values()
                       if s['name'] == VEHICLE_CAMERA_COEFFICIENTS[0] and s['section'] > 0)
    for name, offset in camera_fields:
        definitions = [s for s in coff.symbols.values() if s['name'] == name and s['section'] > 0]
        if (addresses.get(name) != image.OPTIONAL_HEADER.ImageBase + VEHICLE_CAMERA_COEFFICIENTS[1] + offset
                or len(definitions) != 1 or definitions[0]['section'] != camera_base['section']
                or definitions[0]['value'] != camera_base['value'] + offset):
            raise ValueError('Vehicle camera numeric field placement differs: ' + name)
    width = addresses['_g_gameWidth553000']
    racers = addresses['_g_NumRacers']
    wave_prologue = [
        ('sub', 'esp, 0x1c'), ('mov', 'ecx, 0x140'), ('mov', f'eax, dword ptr [{width:#x}]'),
        ('cdq', ''), ('idiv', 'ecx'), ('mov', 'dword ptr [esp + 0xc], eax'),
        *(('push', register) for register in SAVED),
    ]
    lap_prologue = [
        ('push', 'ebx'), ('xor', 'edx, edx'), ('push', 'esi'),
        ('mov', f'eax, dword ptr [{racers:#x}]'), ('push', 'edi'),
        ('cmp', 'eax, edx'), ('push', 'ebp'),
    ]
    notify = addresses['_g_pRaceNotifications']
    add_prologue = [
        ('push', 'esi'), ('mov', f'eax, dword ptr [{notify:#x}]'),
        ('push', 'edi'), ('xor', 'esi, esi'),
    ]
    warning_prologue = [
        ('mov', 'eax, dword ptr [esp + 4]'), ('sub', 'esp, 8'),
        ('mov', 'ecx, eax'), ('shl', 'ecx, 8'), ('push', 'esi'), ('push', 'edi'),
        ('add', 'ecx, eax'),
    ]
    restore = [('pop', register) for register in reversed(SAVED)]
    restore_pair = [('pop', 'edi'), ('pop', 'esi')]
    add_epilogue = [*restore_pair, ('ret', '')]
    warning_epilogues = [
        [('fstp', 'st(0)'), ('pop', 'edi'), ('mov', 'dword ptr [eax], 0x78'),
         ('pop', 'esi'), ('add', 'esp, 8'), ('ret', '')],
        [('fstp', 'st(0)'), *restore_pair, ('add', 'esp, 8'), ('ret', '')],
    ]
    leader_saved = SAVED[:3]
    leader_prologue = [
        ('sub', 'esp, 4'), ('mov', f"eax, dword ptr [{addresses['_g_gameMode527F6C']:#x}]"),
        ('cmp', 'eax, 3'), ('nop', ''), *(('push', register) for register in leader_saved),
    ]
    intro_prologue = [
        ('fld', f"qword ptr [{addresses['_g_RaceTimer']:#x}]"),
        ('fcomp', f'qword ptr [{image.OPTIONAL_HEADER.ImageBase + INTRO_CAMERA_COEFFICIENTS[1]:#x}]'),
        ('sub', 'esp, 4'), *(('push', register) for register in SAVED),
    ]
    fade_prologue = [
        ('mov', 'ecx, dword ptr [esp + 4]'), ('sub', 'esp, 4'), ('xor', 'eax, eax'), ('nop', ''),
        *(('push', register) for register in SAVED),
    ]
    vehicle_camera_prologue = [
        ('sub', 'esp, 4'), ('mov', f"ecx, dword ptr [{addresses['_g_ActiveVehicleIndex']:#x}]"),
        ('mov', 'eax, ecx'), ('shl', 'ecx, 8'), ('push', 'ebx'),
    ]
    smoothing_prologue = [
        ('sub', 'esp, 0x18'), ('mov', f"ecx, dword ptr [{addresses['_g_ActiveVehicleIndex']:#x}]"),
        ('mov', 'eax, ecx'), ('shl', 'ecx, 8'), ('push', 'ebx'), ('push', 'esi'),
        ('add', 'ecx, eax'), ('fild', 'dword ptr [esp + 0x24]'), ('push', 'edi'),
        ('lea', 'edx, [ecx + ecx*8]'), ('push', 'ebp'), ('nop', ''),
    ]
    gear_prologue = [
        ('sub', 'esp, 4'), ('push', 'ebx'), ('push', 'esi'),
        ('mov', 'esi, dword ptr [esp + 0x10]'), ('push', 'edi'), ('push', 'ebp'),
        ('mov', f"ecx, dword ptr [{addresses['_g_pVehicleCameraStates']:#x}]"),
    ]
    smoothing_epilogues = [
        [*restore, ('fadd', 'qword ptr [eax]'), ('fstp', 'qword ptr [eax]'),
         ('add', 'esp, 0x18'), ('ret', '')],
        [('pop', 'ebp'), ('pop', 'edi'), ('pop', 'esi'),
         ('mov', 'dword ptr [edx + ecx + 0xb0], eax'),
         ('mov', 'dword ptr [edx + ecx + 0xac], ebx'), ('pop', 'ebx'),
         ('add', 'esp, 0x18'), ('ret', '')],
    ]
    finish = [('add', 'esp, 4'), ('ret', '')]
    leader_epilogue = [*(('pop', register) for register in reversed(leader_saved)), *finish]
    confirm_prologue = [
        ('sub', 'esp, 4'), ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'),
        ('mov', f"esi, dword ptr [{addresses['_g_pGameSurfaceBuffer563D40']:#x}]"),
    ]
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    frames = {
        CONFIRM: verify_frame(coff, image, addresses, records, CONFIRM, confirm_prologue,
                              [[('nop', ''), ('pop', 'edi'), ('pop', 'esi'), ('pop', 'ebx'), *finish]],
                              1, ('ebx', 'esi', 'edi')),
        GEAR: verify_frame(coff, image, addresses, records, GEAR, gear_prologue,
                           [[*restore, *finish]], 1),
        SMOOTHING: verify_frame(coff, image, addresses, records, SMOOTHING, smoothing_prologue,
                                smoothing_epilogues, 6),
        VEHICLE_CAMERA: verify_frame(coff, image, addresses, records, VEHICLE_CAMERA,
                                    vehicle_camera_prologue, [[('pop', 'ebx'), *finish]], 1, ('ebx',)),
        LEADER: verify_frame(coff, image, addresses, records, LEADER, leader_prologue,
                             [leader_epilogue] * 4, 1, leader_saved),
        INTRO_CAMERA: verify_frame(coff, image, addresses, records, INTRO_CAMERA, intro_prologue,
                                   [[*restore, *finish]], 1),
        PALETTE_FADE: verify_frame(coff, image, addresses, records, PALETTE_FADE, fade_prologue,
                                   [[*restore, *finish]], 1),
        RACE_SYMBOL: verify_frame(coff, image, addresses, records, RACE_SYMBOL, wave_prologue,
                                  [[*restore, ('add', 'esp, 0x1c'), ('ret', '')]], 7),
        LAP_SYMBOL: verify_frame(coff, image, addresses, records, LAP_SYMBOL, lap_prologue,
                                 [[*restore, ('ret', '')]], 0),
        NOTIFY_ADD: verify_frame(coff, image, addresses, records, NOTIFY_ADD, add_prologue,
                                 [add_epilogue, add_epilogue], 0, ('esi', 'edi')),
        NOTIFY_DRAW: verify_frame(coff, image, addresses, records, NOTIFY_DRAW, draw_prologue,
                                  [[*restore, ('add', 'esp, 4'), ('ret', '')]], 1),
        WARNING: verify_frame(coff, image, addresses, records, WARNING, warning_prologue,
                              warning_epilogues, 2, ('esi', 'edi')),
    }
    bind_race_frames(coff.data, frames)
    return frames


def verify_frame(coff, image, addresses, records, symbol, prologue, epilogues, locals_count, saved=SAVED):
    rva, size, arguments = RACE_REGIONS[symbol]
    va = image.OPTIONAL_HEADER.ImageBase + rva
    code = image.get_data(rva, size)
    body, refs = coff.function(symbol)
    if compare_function(code, body, va, refs, addresses)['state'] != 'relocation_match':
        raise ValueError('Race FPO requires a complete matching body: ' + symbol)
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va))
    operations = [(i.mnemonic, i.op_str) for i in instructions]
    exits = [i + 1 for i, op in enumerate(operations) if op == ('ret', '')]
    if (operations[:len(prologue)] != prologue or len(exits) != len(epilogues) or
            exits[-1] != len(operations) or sum(i.size for i in instructions) != size or
            any(operations[end - len(tail):end] != tail for end, tail in zip(exits, epilogues))):
        raise ValueError('Original race frame boundaries differ: ' + symbol)
    last = instructions[len(prologue) - 1]
    prologue_bytes = last.address + last.size - va
    flags = prologue_bytes | (len(saved) << 8) | (int('ebp' in saved) << 12)
    frame = (0, size, locals_count, arguments, flags)
    if [r for r in records if rva <= r[0] < rva + size] != [(rva, *frame[1:])]:
        raise ValueError('Original race FPO differs: ' + symbol)
    return frame


def verify_linked_hud(original, linked, symbols):
    source = pefile.PE(data=original, fast_load=True)
    candidate = pefile.PE(data=linked, fast_load=True)
    base = candidate.OPTIONAL_HEADER.ImageBase
    placements = {}
    for name, following, rva, size, next_rva in (
            (CONFIRM, '_Race_UpdateResultsUi', 0x38880, 466, 0x38a60),
            ('_Race_ExecuteRasterCommands', LEADER, 0x38030, 32, 0x38050),
            (LEADER, MIRROR, 0x38050, 303, 0x38180),
            (INTRO_CAMERA, '_Race_UpdateVehicleObjects', 0x3d410, 297, 0x3d540),
            (VEHICLE_CAMERA, '_Race_UpdateVehicleTransitionParent', 0x42d70, 322, 0x42ec0),
            (SMOOTHING, '_Race_SelectAutomaticGear', 0x44c20, 499, 0x44e20),
            (GEAR, '_Race_UpdateSurfaceVoice', 0x44e20, 378, 0x44fa0),
            ('_Race_DrawImmediatePoint', PALETTE_FADE, 0x45eb0, 112, 0x45f20),
            (PALETTE_FADE, '_Screenshot_SaveTGA', 0x45f20, 278, 0x46040),
            (WARNING, '_Race_DrawPlayerHud', 0x3edf0, 311, 0x3ef30),
            (NOTIFY_ADD, '_Race_UpdateNotifications', 0x41170, 152, 0x41210),
            ('_Race_UpdateNotifications', NOTIFY_DRAW, 0x41210, 54, 0x41250)):
        entry, next_entry = symbols[name], symbols[following]
        linked_rva = entry['address'] - base
        gap = next_rva - rva - size
        fill = b'\xcc' * gap
        if (not entry['function'] or not next_entry['function'] or
                next_entry['address'] - entry['address'] != size + gap or
                source.get_data(rva + size, gap) != fill or
                candidate.get_data(linked_rva + size, gap) != fill):
            raise ValueError('Linked race HUD relative placement differs: ' + name)
        placements[name] = {'original_rva': rva, 'linked_rva': linked_rva, 'padding_bytes': gap}
    for name, following, rva, frame, next_rva in (
            (MIRROR, RACE_SYMBOL, 0x38180, (0, 141, 0, 1, 5137), 0x38210),
            (NOTIFY_DRAW, '_Race_RestorePalette', 0x41250, (0, 260, 1, 0, 5131), 0x41360)):
        placements[name] = verify_linked_c_successor(
            original, linked, symbols, name, following, 'race.obj', rva, frame, next_rva)
    return placements
