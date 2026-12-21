"""Verify manually scheduled menu instruction and FPO records."""

import struct

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

from import_thunks import relocated_operands
from matching_core import Coff, compare_function
from transition_wave_frames import MENU_COEFFICIENTS, readonly_span, verify_coefficients
from windows_debug import (FPO, bind_compiler_frame, compiler_frame_offset, debug_overlay,
                           verify_compiler_fpo_absence, verify_linked_fpo_absence,
                           verify_compiler_fpo_frame, verify_linked_fpo_frame,
                           verify_linked_c_successor)

SOURCE = 'decomp/src/menu.c'
NODE = '_Menu_DrawBackgroundNode'
GLYPH = '_Menu_DrawGlyph'
ADD_GROUP = '_Menu_AddItemGroup'
UPDATE_GROUPS = '_Menu_UpdateItemGroups'
INIT_DATA = '_Menu_InitMenuData'
TICK = '_Menu_Tick'
INIT_ASSETS = '_Menu_InitAssets'
WAVE = '_Menu_DrawTransitionWave'
SCRIPT_FRAME = '_Menu_RenderScriptPlayerFrame'
RESTORE_SETTINGS = '_Menu_RestoreSettingsCallback'
PREVIEW = '_Menu_UpdateVehiclePreview'
DRAW_PAGE = '_Menu_DrawPageWidgets'
TRANSITION = '_Menu_TransitionPage'
WIDGET_ELEMENT = '_Menu_DrawWidgetElement'
WIDGET_SPRITE = '_Menu_RefreshWidgetSprite'
HUD_TEXT = '_Menu_DrawHUDText'
LOBBY = '_Menu_NetworkLobbyTick'
SYNC = '_Menu_SyncMultiplayerTransition'
LOAD_READY = '_Menu_WaitForLoadReady'
START_READY = '_Menu_WaitForStartReady'
RECEIVE_RACE = '_Menu_ReceiveRaceState'
SEND_RACE = '_Menu_SendRaceState'
CAR_MODEL = '_Menu_DrawCarModel'
CAR_COEFFICIENTS = ('_g_menuCarCameraCoefficients', 0x79288, 3 * 8)
CENTROID = '_Menu_ComputeTrackCentroid'
GRID_LOAD = '_Menu_LoadSpatialGrid'
GRID_BUILD = '_Menu_BuildSpatialGrid'
GRID_SAVE = '_Menu_SaveSpatialGrid'
GRID_POPULATE = '_Menu_PopulateSpatialGridCell'
GRID_EMIT = '_Menu_EmitSpatialTreeNodeTriangles'
SPLINE_NODE = '_Menu_FindTrackSplineNode'
SHUTDOWN = '_Menu_Shutdown'
RASTER_BRIDGE = '_Menu_ExecuteRasterCommands'
RASTER_BRIDGE_RVA = 0xc720
RASTER_BRIDGE_SIZE = 32
RASTER_INIT = '_Menu_InitRasterizer'
RASTER_INIT_RVA = 0x2be0
RASTER_INIT_FRAME = (0, 27, 0, 3, 0x202)
SHUTDOWN_RVA = 0x38f0
SHUTDOWN_FRAME = (0, 527, 0, 0, 257)
TICK_COEFFICIENTS = '_g_menuTickCoefficients'
TICK_COEFFICIENTS_RVA = 0x79060
TICK_COEFFICIENTS_BYTES = 21 * 8
REGIONS = {
    NODE: (0x11c0, 1293, 16, 1),
    GLYPH: (0x1730, 268, 4, 5),
    '_Menu_ClearItemGroups': (0x1850, 243, 0, 0),
    '_Menu_ClearItemGroupsAlt': (0x1950, 243, 0, 0),
    ADD_GROUP: (0x1a50, 1078, 20, 2),
    UPDATE_GROUPS: (0x1f00, 333, 20, 0),
    INIT_DATA: (0x29a0, 575, 4, 0),
    TICK: (0x2c00, 3307, 8, 0),
    INIT_ASSETS: (0x3e80, 1165, 0, 0),
    WAVE: (0x43f0, 440, 32, 2),
    RESTORE_SETTINGS: (0x4740, 65, 0, 2),
    SCRIPT_FRAME: (0xc740, 207, 0, 0),
    PREVIEW: (0x109d0, 287, 4, 0),
    DRAW_PAGE: (0x10af0, 556, 32, 0),
    TRANSITION: (0x11640, 792, 12, 1),
    WIDGET_ELEMENT: (0x11960, 419, 0, 2),
    WIDGET_SPRITE: (0x11b40, 627, 0, 3),
    HUD_TEXT: (0x133d0, 259, 24, 7),
    LOBBY: (0xcec0, 818, 288, 2),
    SYNC: (0xd200, 456, 8, 2),
    LOAD_READY: (0xd3d0, 492, 8, 1),
    START_READY: (0xd5c0, 470, 8, 1),
    RECEIVE_RACE: (0xd7a0, 2289, 8, 5),
    SEND_RACE: (0xe0a0, 1514, 0, 3),
    CAR_MODEL: (0xc5a0, 370, 4, 6),
    CENTROID: (0x15ee0, 447, 0, 0),
    GRID_LOAD: (0x12670, 302, 4, 2),
    GRID_BUILD: (0x129d0, 373, 0, 6),
    GRID_SAVE: (0x127c0, 524, 12, 2),
    GRID_POPULATE: (0x12b50, 477, 4, 3),
    GRID_EMIT: (0x12d70, 585, 8, 5),
    SPLINE_NODE: (0x160b0, 267, 0, 3),
}
REMAP = {'_g_menuGlyphRemapUpper': 0xbcd54, '_g_menuGlyphRemapLower': 0xbcd48}
KEY_TEXT = '_g_menuKeyNameText'
KEY_DEFAULTS = '_g_menuDefaultKeys'
KEY_SCAN = '_g_menuScanText'
KEY_NAMES = '_g_menuKeyNames'
KEY_POOLS = {
    KEY_TEXT: (0x92b00, 1732, 0),
    '_g_menuKeyOptionLabels': (0x91f8c, 40, 4),
}
KEY_TABLES = {
    **KEY_POOLS,
    KEY_DEFAULTS: (0x931c8, 256, 0),
    KEY_SCAN: (0x932c8, 84, 0),
    KEY_NAMES: (0x93320, 1024, 0),
}
KEY_SPAN = (0x92b00, 3104)
KEY_SPAN_FIELDS = (KEY_TEXT, KEY_DEFAULTS, KEY_SCAN, KEY_NAMES)
KEY_PADDING = (0x931c4, 0x9331c)


def original_frame(symbol, code, va, upper, addresses):
    instructions = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va))
    operations = [(i.mnemonic, i.op_str) for i in instructions]
    _, size, local_bytes, arguments = REGIONS[symbol]
    registers = ('ebx', 'esi', 'edi', 'ebp')
    if symbol == NODE:
        prologue = [('sub', 'esp, 0x10'), *(('push', register) for register in registers)]
        returns = 1
    elif symbol == GLYPH:
        prologue = [
            ('mov', 'edx, dword ptr [esp + 0xc]'), ('sub', 'esp, 4'), ('dec', 'edx'),
            ('nop', ''), ('mov', 'ecx, dword ptr [esp + 0xc]'), ('push', 'ebx'),
            ('mov', 'eax, dword ptr [esp + 0xc]'), ('push', 'esi'), ('push', 'edi'),
            ('mov', f'ebx, dword ptr [{upper:#x}]'), ('imul', 'edx, ecx'), ('push', 'ebp'),
        ]
        returns = 2
    elif symbol == ADD_GROUP:
        group_count = addresses['_g_menuGroupCount']
        prologue = [
            ('sub', 'esp, 0x14'), ('mov', f'eax, dword ptr [{group_count:#x}]'),
            ('push', 'ebx'), ('lea', 'ecx, [eax*4 + 4]'),
            ('push', 'esi'), ('push', 'edi'), ('push', 'ebp'),
            ('mov', f"esi, dword ptr [{addresses['_g_menuGroups']:#x}]"),
        ]
        returns = 1
    elif symbol == UPDATE_GROUPS:
        group_count = addresses['_g_menuGroupCount']
        prologue = [
            ('sub', 'esp, 0x14'), ('xor', 'eax, eax'),
            ('mov', f'ecx, dword ptr [{group_count:#x}]'), ('nop', ''),
            ('mov', 'dword ptr [esp + 8], eax'), ('push', 'ebx'),
            ('push', 'esi'), ('cmp', 'ecx, eax'), ('push', 'edi'), ('push', 'ebp'),
        ]
        returns = 1
    elif symbol == INIT_DATA:
        registers = ('esi', 'edi')
        prologue = [('sub', 'esp, 4'), *(('push', register) for register in registers)]
        returns = 1
    elif symbol == TICK:
        prologue = [
            ('sub', 'esp, 8'), ('mov', f"eax, dword ptr [{addresses['_g_menuSubState']:#x}]"),
            ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'), ('xor', 'ebx, ebx'),
            ('push', 'ebp'), ('cmp', 'eax, ebx'),
        ]
        returns = 2
    elif symbol == RESTORE_SETTINGS:
        registers = ('ebx', 'esi', 'edi')
        prologue = [('mov', 'al, byte ptr [esp + 8]'), ('push', 'ebx'),
                    ('push', 'esi'), ('cmp', 'al, 6'), ('push', 'edi')]
        returns = 1
    elif symbol == SCRIPT_FRAME:
        registers = ('ebx', 'esi', 'edi')
        prologue = [('push', register) for register in registers]
        returns = 1
    elif symbol == PREVIEW:
        registers = ('ebx', 'esi', 'edi')
        runtime = addresses['_g_menuPageRuntime']
        prologue = [
            ('sub', 'esp, 4'), ('mov', f'eax, dword ptr [{runtime + 0x2d0:#x}]'),
            ('push', 'ebx'), ('mov', 'ecx, dword ptr [eax + 0x14]'),
            ('push', 'esi'), ('mov', f'dword ptr [{runtime + 0x104:#x}], ecx'),
            ('push', 'edi'),
        ]
        returns = 2
    elif symbol == DRAW_PAGE:
        runtime = addresses['_g_menuPageRuntime']
        prologue = [
            ('sub', 'esp, 0x20'), ('mov', f'eax, dword ptr [{runtime + 0x2d0:#x}]'),
            ('push', 'ebx'), ('mov', 'ecx, dword ptr [eax + 0xc]'), ('push', 'esi'),
            ('push', 'edi'), ('push', 'ebp'), ('xor', 'edi, edi'),
        ]
        returns = 1
    elif symbol == TRANSITION:
        prologue = [('sub', 'esp, 0xc'), ('cmp', 'word ptr [esp + 0x10], 0'),
                    *(('push', register) for register in registers)]
        returns = 4
    elif symbol == WIDGET_ELEMENT:
        registers = ('ebx', 'esi', 'edi')
        prologue = [('push', 'ebx'), ('push', 'esi'), ('mov', 'esi, dword ptr [esp + 0xc]'),
                    ('push', 'edi')]
        returns = 2
    elif symbol == WIDGET_SPRITE:
        runtime = addresses['_g_menuPageRuntime']
        prologue = [
            ('push', 'ebx'), ('mov', f'edx, dword ptr [{runtime + 0x2d0:#x}]'),
            ('push', 'esi'), ('add', 'edx, 0x10'), ('mov', 'esi, dword ptr [esp + 0xc]'),
            ('push', 'edi'), ('push', 'ebp'), ('mov', 'edi, dword ptr [edx]'),
        ]
        returns = 5
    elif symbol == HUD_TEXT:
        prologue = [
            ('mov', 'eax, dword ptr [esp + 8]'), ('sub', 'esp, 0x18'),
            ('imul', 'eax, dword ptr [esp + 0x2c]'), ('mov', 'ecx, dword ptr [esp + 0x30]'),
            ('push', 'ebx'), ('mov', 'edx, dword ptr [esp + 0x28]'), ('push', 'esi'),
            ('mov', 'si, word ptr [ecx + 4]'), ('push', 'edi'),
            ('mov', 'dword ptr [esp + 0x14], eax'), ('push', 'ebp'),
        ]
        returns = 1
    elif symbol == LOBBY:
        prologue = [
            ('sub', 'esp, 0x120'), ('push', 'ebx'), ('push', 'esi'),
            ('mov', 'esi, dword ptr [esp + 0x12c]'), ('push', 'edi'), ('push', 'ebp'),
        ]
        returns = 2
    elif symbol in (SYNC, LOAD_READY, START_READY, RECEIVE_RACE):
        state = 'ecx' if symbol == SYNC else 'eax'
        prologue = [
            ('mov', 'eax, dword ptr [esp + 4]'), ('sub', 'esp, 8'), ('push', 'ebx'),
            ('mov', f'{state}, dword ptr [eax]'), ('push', 'esi'), ('cmp', f'{state}, 3'),
            ('push', 'edi'), ('push', 'ebp'),
        ]
        returns = 1 if symbol == SYNC else 2
    elif symbol == SEND_RACE:
        prologue = [('mov', 'eax, dword ptr [esp + 4]'),
                    *(('push', register) for register in registers), ('mov', 'eax, dword ptr [eax]')]
        returns = 1
    elif symbol == CAR_MODEL:
        registers = ('ebx', 'esi', 'edi')
        placements = addresses['_g_menuCarPlacementsBuffer']
        prologue = [
            ('sub', 'esp, 4'), ('xor', 'edx, edx'), ('mov', f'eax, dword ptr [{placements:#x}]'),
            ('add', 'eax, 8'), ('push', 'ebx'), ('mov', 'ecx, dword ptr [esp + 0xc]'),
            ('push', 'esi'), ('push', 'edi'),
        ]
        returns = 1
    elif symbol == CENTROID:
        cursor = addresses['_g_FilteredTrianglesCursor']
        triangles = addresses['_g_FilteredTriangles']
        header = addresses['_g_pTrackModelHeader']
        prologue = [
            ('mov', f'dword ptr [{cursor:#x}], {triangles:#x}'), ('push', 'ebx'),
            ('mov', f'eax, dword ptr [{header:#x}]'), ('push', 'esi'), ('push', 'edi'),
            ('push', 'ebp'), ('xor', 'edi, edi'),
        ]
        returns = 1
    elif symbol == GRID_LOAD:
        prologue = [('mov', 'eax, dword ptr [esp + 4]'), ('sub', 'esp, 4'),
                    *(('push', register) for register in registers)]
        returns = 1
    elif symbol == GRID_BUILD:
        prologue = [
            ('push', 'ebx'), ('push', 'esi'), ('mov', 'esi, dword ptr [esp + 0x10]'),
            ('push', 'edi'), ('mov', 'edi, dword ptr [esp + 0x18]'), ('push', 'ebp'),
        ]
        returns = 5
    elif symbol == GRID_SAVE:
        prologue = [('sub', 'esp, 0xc'), *(('push', register) for register in registers)]
        returns = 1
    elif symbol == GRID_POPULATE:
        prologue = [
            ('mov', 'edx, dword ptr [esp + 4]'), ('sub', 'esp, 4'),
            ('mov', 'word ptr [edx + 8], 0'), ('push', 'ebx'), ('mov', 'dword ptr [edx], 0'),
            ('mov', 'dword ptr [edx + 4], 0'), ('mov', 'word ptr [edx + 0xa], 0'),
            ('push', 'esi'), ('push', 'edi'), ('push', 'ebp'),
        ]
        returns = 1
    elif symbol == GRID_EMIT:
        prologue = [
            ('mov', 'ecx, dword ptr [esp + 4]'), ('sub', 'esp, 8'), ('add', 'ecx, 8'),
            ('nop', ''), ('mov', 'edx, dword ptr [esp + 0xc]'), ('push', 'ebx'),
            ('mov', 'dword ptr [esp + 4], ecx'), ('push', 'esi'), ('push', 'edi'),
            ('mov', 'eax, dword ptr [edx]'), ('mov', 'dword ptr [esp + 0x10], 0'), ('push', 'ebp'),
        ]
        returns = 1
    elif symbol == SPLINE_NODE:
        prologue = [
            ('mov', 'dx, word ptr [esp + 4]'), ('push', 'ebx'), ('push', 'esi'),
            ('mov', f"ecx, dword ptr [{addresses['_g_TrackSplineCount']:#x}]"),
            ('movsx', 'eax, dx'), ('push', 'edi'), ('cmp', 'eax, ecx'), ('push', 'ebp'),
        ]
        returns = 2
    elif symbol == WAVE:
        prologue = [('sub', 'esp, 0x20'), *(('push', register) for register in registers)]
        returns = 1
    elif symbol == INIT_ASSETS:
        prologue = [
            ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'), ('xor', 'esi, esi'),
            ('push', 'ebp'),
            ('mov', f"dword ptr [{addresses['_g_menuExitRequested']:#x}], esi"),
        ]
        returns = 1
    else:
        group_count = addresses['_g_menuGroupCount']
        prologue = [
            ('push', 'ebx'), ('mov', f'eax, dword ptr [{group_count:#x}]'),
            ('push', 'esi'), ('push', 'edi'), ('push', 'ebp'), ('xor', 'esi, esi'),
        ]
        returns = 1
    epilogue = [('pop', register) for register in reversed(registers)]
    if local_bytes:
        adjustment = f'esp, {local_bytes:#x}' if local_bytes >= 10 else f'esp, {local_bytes}'
        epilogue.append(('add', adjustment))
    epilogue.append(('ret', ''))
    exits = [i + 1 for i, operation in enumerate(operations) if operation == ('ret', '')]
    epilogues = [epilogue] * returns
    if symbol == TICK:
        counter = addresses['_g_menuPresentedFrameCount']
        result = addresses['_g_menuTickResult']
        epilogues[-1] = [
            ('mov', f'eax, dword ptr [{counter:#x}]'), ('pop', 'ebp'), ('inc', 'eax'),
            ('pop', 'edi'), ('pop', 'esi'), ('mov', f'dword ptr [{counter:#x}], eax'),
            ('mov', f'eax, dword ptr [{result:#x}]'), ('pop', 'ebx'),
            ('add', 'esp, 8'), ('ret', ''),
        ]
    if symbol == START_READY:
        epilogues[0] = [*epilogue[:3], ('mov', 'dword ptr [eax + 8], 4'), *epilogue[3:]]
    if symbol == TRANSITION:
        runtime = addresses['_g_menuPageRuntime']
        epilogues[0] = [epilogue[0], ('mov', f'dword ptr [{runtime + 0x16c:#x}], 1'), *epilogue[1:]]
    if symbol == PREVIEW:
        epilogues = [
            [epilogue[0], ('mov', f'dword ptr [{runtime + 0x16c:#x}], 0'), *epilogue[1:]],
            [epilogue[0], ('mov', f"dword ptr [{addresses['_g_menuVehiclePreviewFirstFrame']:#x}], 0"), *epilogue[1:]],
        ]
    if symbol == SPLINE_NODE:
        result = addresses['_g_SplineResultNodeId']
        epilogues = [[epilogue[0], ('mov', f'word ptr [{result:#x}], ax'), *epilogue[1:]]] * returns
    if (len(code) != size or operations[:len(prologue)] != prologue or len(exits) != returns or
            exits[-1] != len(operations) or
            any(operations[end-len(tail):end] != tail for end, tail in zip(exits, epilogues))):
        raise ValueError('Original menu frame instructions differ: ' + symbol)
    last = instructions[len(prologue) - 1]
    end = last.address + last.size - va
    uses_ebp = int('ebp' in registers)
    return (0, size, local_bytes // 4, arguments, end | (len(registers) << 8) | (uses_ebp << 12))


def bind_frames(data, frames):
    if set(frames) != set(REGIONS):
        raise ValueError('Menu frame binding requires all complete bodies')
    before = Coff(data)
    indices = {}
    occupied = set()
    for symbol, (_, size, local_bytes, arguments) in REGIONS.items():
        if tuple(frames[symbol][:4]) != (0, size, local_bytes // 4, arguments):
            raise ValueError('Menu frame binding changed the declared extent or stack: ' + symbol)
        offset = compiler_frame_offset(data, symbol, (0, size, 0, arguments, 0))
        span = set(range(offset, offset + FPO.size))
        if occupied & span:
            raise ValueError('Menu frame placeholders overlap')
        occupied.update(span)
        index, = (i for i in range(len(before.sections))
                  if before.take(20 + 40 * i, 8) == b'.debug$F' and
                  before.sections[i]['relocations'] == [(0, symbol, 7)])
        indices[index] = symbol
    for symbol, (_, size, _, arguments) in REGIONS.items():
        data = bind_compiler_frame(data, symbol, (0, size, 0, arguments, 0), frames[symbol])
    after = Coff(data)
    if before.symbols != after.symbols or len(before.sections) != len(after.sections):
        raise ValueError('Menu frame conversion changed symbol or section ownership')
    for index, (old, bound) in enumerate(zip(before.sections, after.sections, strict=True)):
        if index in indices:
            expected = {**old, 'data': FPO.pack(*frames[indices[index]])}
            if bound != expected:
                raise ValueError('Menu frame conversion changed frame ownership')
        elif old != bound:
            raise ValueError('Menu frame conversion changed a foreign section')
    return data


def verify_linked_restore_frame(original, linked, symbols):
    """Require the original frame at the already restored callback position."""
    source = pefile.PE(data=original, fast_load=True)
    candidate = pefile.PE(data=linked, fast_load=True)
    rva, size, _, _ = REGIONS[RESTORE_SETTINGS]
    frame = original_frame(RESTORE_SETTINGS, source.get_data(rva, size),
                           source.OPTIONAL_HEADER.ImageBase + rva, None, {})
    expected = (rva, *frame[1:])
    entry = symbols.get(RESTORE_SETTINGS)
    if (not entry or not entry['function'] or entry['owner'] != 'menu.obj' or
            entry['address'] != candidate.OPTIONAL_HEADER.ImageBase + rva):
        raise ValueError('Linked menu restore frame owner or placement differs')
    for label, image in [('Original', original), ('Linked', linked)]:
        rows = FPO.iter_unpack(debug_overlay(image)[2])
        overlapping = [row for row in rows if row[0] < rva + size and row[0] + row[1] > rva]
        if overlapping != [expected]:
            raise ValueError(label + ' menu restore FPO presence or fields differ')
    return {'symbol': RESTORE_SETTINGS, 'original_rva': rva, 'linked_rva': rva,
            'native_bytes': size, 'linked_fpo': list(expected)}


def table_bytes(image, rva, size):
    section = image.get_section_by_rva(rva)
    data = image.get_data(rva, size)
    if (section is None or section.Characteristics & 0x600000e0 != 0x40000040 or
            rva + size > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData) or
            len(data) != size):
        raise ValueError(f'Menu key table must be file-backed non-code data at {rva:#x}')
    return data


def key_relocations(image):
    image.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_BASERELOC']])
    return relocated_operands(image)


def table_fixups(relocations, rva, size):
    return {slot - rva for slot in relocations if rva - 3 <= slot < rva + size}


def original_key_targets(image, relocations):
    rva, size, _ = KEY_TABLES[KEY_NAMES]
    slots = range(0, size, 4)
    if table_fixups(relocations, rva, size) != set(slots):
        raise ValueError('Original menu key-name pointer sites differ')
    base = image.OPTIONAL_HEADER.ImageBase
    names = []
    for (va,) in struct.iter_unpack('<I', table_bytes(image, rva, size)):
        matches = [(name, va - base - pool)
                   for name, (pool, width, _) in KEY_POOLS.items() if base + pool <= va < base + pool + width]
        if len(matches) != 1:
            raise ValueError('Original menu key name points outside the text pools')
        names.append(matches[0])
    return names


def verify_compiled_keys(coff, image, addresses):
    base = image.OPTIONAL_HEADER.ImageBase
    for name in (KEY_DEFAULTS, KEY_SCAN, KEY_NAMES):
        if addresses.get(name) != base + KEY_TABLES[name][0]:
            raise ValueError('Original menu key table correspondence differs: ' + name)
    relocations = key_relocations(image)
    targets = original_key_targets(image, relocations)
    key_symbols = {}
    for name in KEY_TABLES:
        definitions = [s for s in coff.symbols.values() if s['name'] == name and s['section'] > 0]
        if len(definitions) != 1:
            raise ValueError('Menu key table requires one source definition: ' + name)
        key_symbols[name], = definitions
    anchor = key_symbols[KEY_TEXT]
    contribution = coff.sections[anchor['section'] - 1]
    original_start, original_size = KEY_SPAN
    span_start = anchor['value']
    if (contribution['flags'] & 0xe00000e0 != 0xc0000040 or
            span_start + original_size > contribution['size']):
        raise ValueError('Compiled menu key span must be file-backed writable data')
    for rva in KEY_PADDING:
        off = span_start + rva - original_start
        if (table_bytes(image, rva, 4) != bytes(4) or contribution['data'][off:off + 4] != bytes(4) or
                table_fixups(relocations, rva, 4) or
                any(off - 3 <= slot < off + 4 for slot, _, _ in contribution['relocations'])):
            raise ValueError('Menu key span alignment padding differs')
    for name, (rva, size, member) in KEY_TABLES.items():
        symbol = key_symbols[name]
        if name in KEY_SPAN_FIELDS and (
                symbol['section'] != anchor['section'] or symbol['value'] - span_start != rva - original_start):
            raise ValueError('Compiled menu key placement differs: ' + name)
        section = coff.sections[symbol['section'] - 1]
        start = symbol['value'] + member
        end = start + size
        if section['flags'] & 0x600000e0 != 0x40000040 or end > section['size']:
            raise ValueError('Compiled menu key table must be initialized non-code data: ' + name)
        data = section['data'][start:end]
        refs = [(slot - start, target, kind) for slot, target, kind in section['relocations']
                if start - 3 <= slot < end]
        if name == KEY_NAMES:
            expected = [(i * 4, target, 6) for i, (target, _) in enumerate(targets)]
            addends = [(offset + KEY_POOLS[target][2],) for target, offset in targets]
            if sorted(refs) != expected or list(struct.iter_unpack('<I', data)) != addends:
                raise ValueError('Compiled menu key-name pointers or addends differ')
        elif refs or table_fixups(relocations, rva, size) or data != table_bytes(image, rva, size):
            raise ValueError('Compiled menu key bytes differ: ' + name)


def verify_linked_keys(source, candidate, symbols):
    targets = original_key_targets(source, key_relocations(source))
    relocations = key_relocations(candidate)
    base = candidate.OPTIONAL_HEADER.ImageBase
    original_start, size = KEY_SPAN
    linked_start = symbols[KEY_TEXT]['address'] - base
    for image, rva in ((source, original_start), (candidate, linked_start)):
        table_bytes(image, rva, size)
        if image.get_section_by_rva(rva).Characteristics & 0xe00000e0 != 0xc0000040:
            raise ValueError('Menu key span requires writable initialized PE storage')
    for rva in KEY_PADDING:
        linked_rva = linked_start + rva - original_start
        if table_bytes(candidate, linked_rva, 4) != bytes(4) or table_fixups(relocations, linked_rva, 4):
            raise ValueError('Linked key span alignment padding differs')
    for name, (rva, size, member) in KEY_TABLES.items():
        entry = symbols[name]
        if entry['function'] or entry['owner'] != 'menu.obj':
            raise ValueError('Linked menu key owner differs: ' + name)
        linked_rva = entry['address'] + member - base
        if name in KEY_SPAN_FIELDS and linked_rva - linked_start != rva - original_start:
            raise ValueError('Linked menu key placement differs: ' + name)
        data = table_bytes(candidate, linked_rva, size)
        fixups = table_fixups(relocations, linked_rva, size)
        if name == KEY_NAMES:
            expected = [(symbols[target]['address'] + KEY_POOLS[target][2] + offset,)
                        for target, offset in targets]
            if fixups != set(range(0, size, 4)) or list(struct.iter_unpack('<I', data)) != expected:
                raise ValueError('Linked menu key-name pointers or fixups differ')
        elif fixups or data != table_bytes(source, rva, size):
            raise ValueError('Linked menu key bytes differ: ' + name)
    return {'key_name_pointers': len(targets), 'default_key_bytes': KEY_TABLES[KEY_DEFAULTS][1],
            'original_span_rva': original_start, 'linked_span_rva': linked_start, 'span_bytes': KEY_SPAN[1]}


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    verify_compiled_keys(coff, image, addresses)
    verify_coefficients(coff, image, addresses, MENU_COEFFICIENTS)
    verify_coefficients(coff, image, addresses, CAR_COEFFICIENTS)
    _, car_rva, car_size = CAR_COEFFICIENTS
    if readonly_span(image, car_rva, car_size) != struct.pack('<3d', 240.0, 1000.0, -460.0):
        raise ValueError('Original car camera coefficients differ')
    if addresses[TICK_COEFFICIENTS] != base + TICK_COEFFICIENTS_RVA:
        raise ValueError('Original menu tick coefficient correspondence differs')
    definitions = [s for s in coff.symbols.values() if s['name'] == TICK_COEFFICIENTS and s['section'] > 0]
    if len(definitions) != 1:
        raise ValueError('Menu tick requires one compiled coefficient definition')
    coeff = definitions[0]
    output = coff.sections[coeff['section'] - 1]
    start = coeff['value']
    end = start + TICK_COEFFICIENTS_BYTES
    expected = tick_coefficient_bytes(image, TICK_COEFFICIENTS_RVA)
    if (output['flags'] & 0xe0000060 != 0x40000040 or output['data'][start:end] != expected or
            any(start - 3 <= at < end for at, _, _ in output['relocations'])):
        raise ValueError('Compiled menu tick coefficient span differs')
    for symbol, rva in REMAP.items():
        section = image.get_section_by_rva(rva)
        if (addresses.get(symbol) != base + rva or image.get_data(rva, 4) != bytes(4) or
                section is None or not section.Characteristics & 0x80000000 or
                rva + 4 > section.VirtualAddress + section.SizeOfRawData):
            raise ValueError('Original menu remap flag correspondence differs: ' + symbol)
        definitions = [s for s in coff.symbols.values() if s['name'] == symbol and s['section'] > 0]
        if len(definitions) != 1:
            raise ValueError('Menu remap flag lacks one compiled definition: ' + symbol)
        [definition] = definitions
        output = coff.sections[definition['section'] - 1]
        offset = definition['value']
        if (not output['flags'] & 0x80000000 or output['data'][offset:offset + 4] != bytes(4) or
                any(offset - 3 <= at < offset + 4 for at, _, _ in output['relocations'])):
            raise ValueError('Compiled menu remap flag initializer differs: ' + symbol)
    bridge_body, bridge_refs = coff.function(RASTER_BRIDGE)
    if compare_function(image.get_data(RASTER_BRIDGE_RVA, RASTER_BRIDGE_SIZE), bridge_body,
                        base + RASTER_BRIDGE_RVA, bridge_refs, addresses)['state'] != 'relocation_match':
        raise ValueError('Menu raster bridge requires its complete matching body')
    verify_compiler_fpo_absence(coff, original, RASTER_BRIDGE,
                               RASTER_BRIDGE_RVA, RASTER_BRIDGE_SIZE)
    verify_compiler_fpo_frame(coff, original, RASTER_INIT,
                              RASTER_INIT_RVA, RASTER_INIT_FRAME, addresses)
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    shutdown_size = SHUTDOWN_FRAME[1]
    shutdown_body, shutdown_refs = coff.function(SHUTDOWN)
    if compare_function(image.get_data(SHUTDOWN_RVA, shutdown_size), shutdown_body,
                        base + SHUTDOWN_RVA, shutdown_refs, addresses)['state'] != 'relocation_match':
        raise ValueError('Menu shutdown requires a complete matching C body')
    native_rows = [s for i, s in enumerate(coff.sections)
                   if coff.take(20 + i * 40, 8) == b'.debug$F' and
                   any(name == SHUTDOWN for _, name, _ in s['relocations'])]
    original_rows = [r for r in records if SHUTDOWN_RVA <= r[0] < SHUTDOWN_RVA + shutdown_size]
    if (len(native_rows) != 1 or native_rows[0]['relocations'] != [(0, SHUTDOWN, 7)] or
            native_rows[0]['data'] != FPO.pack(*SHUTDOWN_FRAME) or
            original_rows != [(SHUTDOWN_RVA, *SHUTDOWN_FRAME[1:])]):
        raise ValueError('Native menu shutdown FPO differs')
    frames = {}
    for symbol, (rva, size, _, _) in REGIONS.items():
        code = image.get_data(rva, size)
        body, refs = coff.function(symbol)
        if compare_function(code, body, base + rva, refs, addresses)['state'] != 'relocation_match':
            raise ValueError('Menu FPO requires complete matching body: ' + symbol)
        frame = original_frame(symbol, code, base + rva, base + REMAP['_g_menuGlyphRemapUpper'], addresses)
        if [r for r in records if r[0] < rva + size and r[0] + r[1] > rva] != [(rva, *frame[1:])]:
            raise ValueError('Original menu FPO fields differ: ' + symbol)
        frames[symbol] = frame
    bind_frames(coff.data, frames)
    return frames


def tick_coefficient_bytes(image, rva):
    section = image.get_section_by_rva(rva)
    data = image.get_data(rva, TICK_COEFFICIENTS_BYTES)
    if (section is None or section.Characteristics & 0xe0000060 != 0x40000040 or
            rva + TICK_COEFFICIENTS_BYTES > section.VirtualAddress + section.SizeOfRawData or
            len(data) != TICK_COEFFICIENTS_BYTES):
        raise ValueError('Menu tick coefficients must be file-backed read-only data')
    return data


def verify_linked(original, linked, symbols):
    """Verify the restored menu positions and INT3 fill between complete bodies."""
    entries = {NODE: REGIONS[NODE][0], '_Menu_FillSpan': 0x16d0,
               GLYPH: REGIONS[GLYPH][0], '_Menu_FreeBackground': 0x1840,
               ADD_GROUP: REGIONS[ADD_GROUP][0], '_Menu_CountGroupItems': 0x1e90,
               UPDATE_GROUPS: REGIONS[UPDATE_GROUPS][0], '_Menu_CollectMatchingTriangles': 0x2050,
               '_Menu_CountMatchingTriangles': 0x20e0, '_Menu_TestTriangleInBounds': 0x2170,
               '_Menu_TestPointInBounds': 0x2210, INIT_DATA: REGIONS[INIT_DATA][0],
               '_Menu_InitRasterizer': 0x2be0, TICK: REGIONS[TICK][0], SHUTDOWN: SHUTDOWN_RVA,
               '_Menu_TickStub': 0x3b00, '_Menu_InitDisplayMode': 0x3b10, '_Menu_InitAudio': 0x3bc0,
               '_Menu_PlaySound': 0x3d40, '_Menu_FlipScreen': 0x3da0, '_Menu_GetDeltaTime': 0x3df0,
               '_Menu_UpdateAudio': 0x3e70, INIT_ASSETS: REGIONS[INIT_ASSETS][0],
               '_Menu_AddNotification': 0x4310, '_Menu_DrawNotifications': 0x4380,
               WAVE: REGIONS[WAVE][0], '_Menu_SetViewDistanceA': 0x45b0,
               '_Menu_SetViewDistanceB': 0x45e0, '_Menu_ToggleScreenModeCallback': 0x4610,
               RESTORE_SETTINGS: REGIONS[RESTORE_SETTINGS][0], '_Menu_ResetGhostsCallback': 0x4790,
               '_Menu_ApplySettings': 0x4800, '_Menu_InitConfiguration': 0x4a60}
    source = pefile.PE(data=original, fast_load=True)
    base = source.OPTIONAL_HEADER.ImageBase
    candidate = pefile.PE(data=linked, fast_load=True)
    for name, rva in entries.items():
        entry = symbols.get(name)
        if entry is None or not entry['function'] or entry['address'] != base + rva:
            raise ValueError('Linked menu text entry placement differs: ' + name)
    gaps = [(0x16cd, 3), (0x1729, 7), (0x183c, 4), (0x1e86, 10), (0x1efe, 2),
            (0x204d, 3), (0x20d7, 9), (0x2165, 11), (0x2204, 12),
            (0x2bdf, 1), (0x2bfb, 5), (0x38eb, 5), (0x3aff, 1), (0x3b01, 15),
            (0x3bb5, 11), (0x3d3e, 2), (0x3de4, 12), (0x3e65, 11), (0x3e7f, 1),
            (0x430d, 3), (0x437f, 1), (0x43e3, 13), (0x45a8, 8), (0x45da, 6),
            (0x460a, 6), (0x4732, 14), (0x4781, 15), (0x47fd, 3), (0x4a5e, 2)]
    for rva, size in gaps:
        expected = b'\xcc' * size
        if source.get_data(rva, size) != expected or candidate.get_data(rva, size) != expected:
            raise ValueError(f'Menu text padding differs at {rva:#x}')
    coeff_rva = symbols[TICK_COEFFICIENTS]['address'] - base
    if tick_coefficient_bytes(candidate, coeff_rva) != tick_coefficient_bytes(source, TICK_COEFFICIENTS_RVA):
        raise ValueError('Linked menu tick coefficient span differs')
    name, car_rva, car_size = CAR_COEFFICIENTS
    entry = symbols[name]
    car_linked_rva = entry['address'] - base
    if (entry['function'] or entry['owner'] != 'menu.obj' or
            readonly_span(candidate, car_linked_rva, car_size) != readonly_span(source, car_rva, car_size)):
        raise ValueError('Linked car camera coefficients differ')
    relative_entries = {}
    framed_entries = [(SCRIPT_FRAME, '_Menu_InitDefaultSettings', 0xc810),
                      (PREVIEW, '_Menu_DrawPageWidgets', 0x10af0),
                      (DRAW_PAGE, '_Menu_DestroyVehicleSprites', 0x10d20),
                      (TRANSITION, WIDGET_ELEMENT, 0x11960),
                      (WIDGET_ELEMENT, '_Menu_DrawSpriteAlt', 0x11b10),
                      (WIDGET_SPRITE, '_Race_BuildTorqueCurve', 0x11dc0),
                      (CAR_MODEL, '_Menu_ExecuteRasterCommands', 0xc720),
                      (LOBBY, SYNC, 0xd200),
                      (SYNC, LOAD_READY, 0xd3d0),
                      (LOAD_READY, START_READY, 0xd5c0),
                      (START_READY, RECEIVE_RACE, 0xd7a0),
                      (RECEIVE_RACE, SEND_RACE, 0xe0a0),
                      (SEND_RACE, '_Menu_FilterCarIndex', 0xe690),
                      (CENTROID, '_Menu_DrawDebugPointStub', 0x160a0),
                      (SPLINE_NODE, '_Menu_DumpAISplineLists', 0x161c0)]
    relative_pairs = [(name, following, REGIONS[name][0], REGIONS[name][1], next_rva)
                      for name, following, next_rva in framed_entries]
    relative_pairs.extend([
        ('_Menu_FormatLapTime', CAR_MODEL, 0xc520, 114, 0xc5a0),
        ('_Menu_ExecuteRasterCommands', SCRIPT_FRAME, 0xc720, 32, 0xc740),
        ('_Menu_InitDefaultSettings', '_Menu_InitSceneResources', 0xc810, 578, 0xca60),
        ('_Menu_InitSceneResources', '_Menu_LoadTexturePages', 0xca60, 760, 0xcd60),
        ('_Menu_LoadTexturePages', '_Menu_LoadShadeTables', 0xcd60, 145, 0xce00),
        ('_Menu_LoadShadeTables', '_Menu_ResetCarPreviewState', 0xce00, 133, 0xce90),
        ('_Menu_DestroyVehicleSprites', '_Gfx_SetViewDistance', 0x10d20, 73, 0x10d70),
        ('_Gfx_SetViewDistance', '_Menu_ProcessControls', 0x10d70, 15, 0x10d80),
        ('_Menu_PollAudio', TRANSITION, 0x11630, 15, 0x11640),
        ('_Menu_DrawSpriteAlt', WIDGET_SPRITE, 0x11b10, 47, 0x11b40),
        ('_Menu_DrawDebugPointStub', SPLINE_NODE, 0x160a0, 1, 0x160b0),
    ])
    # Include the interleaved routines that retain compiler-generated frames.
    grid = [
        (GRID_LOAD, 0x12670, 302), ('_Menu_FreeSpatialGrid', 0x127a0, 31),
        (GRID_SAVE, 0x127c0, 524), (GRID_BUILD, 0x129d0, 373),
        (GRID_POPULATE, 0x12b50, 477), ('_Menu_RegisterSpatialTreeNodes', 0x12d30, 55),
        (GRID_EMIT, 0x12d70, 585), ('_Menu_RaycastSpatialGrid', 0x12fc0, 958),
        ('_Menu_ComputeSpatialTriangleHeight', 0x13380, 71), (HUD_TEXT, 0x133d0, 259),
        ('_Race_UpdateAiController', 0x134e0, 5749),
    ]
    relative_pairs.extend((name, next_name, rva, size, next_rva)
                          for (name, rva, size), (next_name, next_rva, _) in zip(grid, grid[1:]))
    for current, following, rva, size, original_following in relative_pairs:
        linked_rva = symbols[current]['address'] - base
        next_rva = symbols[following]['address'] - base
        end = rva + size
        linked_end = linked_rva + size
        gap = original_following - end
        fill = b'\xcc' * gap
        if (not symbols[current]['function'] or not symbols[following]['function'] or
                gap < 0 or next_rva - linked_end != gap or
                source.get_data(end, gap) != fill or candidate.get_data(linked_end, gap) != fill):
            raise ValueError('Linked menu relative placement differs: ' + current)
        relative_entries[current] = {'linked_rva': linked_rva, 'next_linked_rva': next_rva, 'padding_bytes': gap}
    relative_entries['_Menu_ResetCarPreviewState'] = verify_linked_c_successor(
        original, linked, symbols, '_Menu_ResetCarPreviewState', LOBBY, 'menu.obj',
        0xce90, (0, 47, 0, 1, 259), 0xcec0)
    return {'entry_rvas': entries, 'int3_padding_bytes': sum(size for _, size in gaps),
            'restore_settings_frame': verify_linked_restore_frame(original, linked, symbols),
            'raster_initializer_frame': verify_linked_fpo_frame(
                original, linked, symbols, RASTER_INIT, RASTER_INIT_RVA, RASTER_INIT_FRAME, 'menu.obj'),
            'raster_bridge_frame': verify_linked_fpo_absence(
                original, linked, symbols, RASTER_BRIDGE, RASTER_BRIDGE_RVA, RASTER_BRIDGE_SIZE, 'menu.obj'),
            'tick_coefficient_rva': coeff_rva, 'relative_entries': relative_entries,
            'page_keys': verify_linked_keys(source, candidate, symbols),
            'car_camera': {'original_rva': car_rva, 'linked_rva': car_linked_rva, 'bytes': car_size}}
