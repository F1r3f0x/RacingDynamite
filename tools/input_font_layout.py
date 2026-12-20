"""Verify writable input, font and display data and their original game readers."""
import struct

import pefile

from import_thunks import relocated_operands
from linked_code import placement
from race_localized_text import stored


TIMER_VA = 0x4ba658
SPAN_SIZE = 128
DATA = {
    '_Ignition_InputTimerState': (0, 'input_timer_state.obj'),
    '_g_nativeInputTimerId': (0, 'input_timer_state.obj'),
    '_g_nativeInputTimerActive': (4, 'input_timer_state.obj'),
    '_g_nativeCharacterMap': (8, 'input.obj'),
    '_g_fontVersion': (96, 'font.obj'),
    '_g_fontSystemInitialized': (108, 'font.obj'),
    '_g_fontStrings': (112, 'font.obj'),
}
# Each entry identifies the complete original function and its HIGHLOW operands
# as (function-relative operand offset, offset within the 128-byte data span).
READERS = {
    '_Input_InitNative': (0x55ac0, 406, 'input.obj', ((0x187, 4), (0x18c, 0))),
    '_Input_InitTimedNative': (0x55c60, 436, 'input.obj', ((0x195, 4), (0x1a6, 0))),
    '_Input_ShutdownNative': (0x55e20, 117, 'input.obj', ((0x5c, 4), (0x64, 0))),
    '_Input_ReinitializeNative': (0x55eb0, 57, 'input.obj', ((0xd, 4),)),
    '_Input_QueueCharacterNative': (0x560e0, 59, 'input.obj', ((0xb, 8),)),
    '_Font_InitSystem': (0x56180, 134, 'font.obj', ((2, 108), (0x1c, 108), (0x31, 112))),
    '_Font_Shutdown': (0x56210, 83, 'font.obj', ((2, 108), (0x2a, 108))),
    '_Font_Parse': (0x56270, 429, 'font.obj', ((5, 108), (0x16, 124))),
}


def check_references(image, first, starts):
    base = image.OPTIONAL_HEADER.ImageBase
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type and first - 3 <= base + entry.rva < first + SPAN_SIZE:
                raise ValueError('Unexpected relocation in keyboard or font data')
    found = {}
    for site in relocated_operands(image):
        offset = image.get_dword_at_rva(site) - first
        if 0 <= offset < SPAN_SIZE:
            found[site] = offset
    expected = {starts[name] + site: offset
                for name, (_, _, _, refs) in READERS.items() for site, offset in refs}
    if found != expected:
        raise ValueError('Keyboard or font data reference differs')
    return len(found)


def verify_linked(original, linked, symbols):
    before = pefile.PE(data=original)
    after = pefile.PE(data=linked)
    native = stored(before, TIMER_VA, SPAN_SIZE, b'.data')
    if (native[:8] != bytes(8) or native[92:108] != bytes(4) + b'Font 1.00.2\0' or
            native[108:] != bytes(4) + b'fontExit()\0\0LFT\0'):
        raise ValueError('Original timer values, font version or font state differ')
    starts = set()
    for name, (offset, owner) in DATA.items():
        row = symbols.get(name)
        if not row or row['function'] or row['owner'] != owner:
            raise ValueError('Keyboard or font data owner differs: ' + name)
        starts.add(row['address'] - offset)
    if len(starts) != 1:
        raise ValueError('Keyboard or font data spacing differs')
    first, = starts
    if stored(after, first, SPAN_SIZE, b'.data') != native:
        raise ValueError('Linked keyboard or font data contents differ')
    native_entries = {}
    linked_entries = {}
    for name, (rva, size, owner, _) in READERS.items():
        row = symbols.get(name)
        if not row:
            raise ValueError('Missing keyboard or font data reader: ' + name)
        placement(after, name, row, size, owner)
        native_entries[name] = rva
        linked_entries[name] = row['address'] - after.OPTIONAL_HEADER.ImageBase
    check_references(before, TIMER_VA, native_entries)
    references = check_references(after, first, linked_entries)
    return dict(original_va=TIMER_VA, linked_va=first, initialized_bytes=SPAN_SIZE,
                map_bytes=84, version_bytes=12, state_bytes=20, readers=len(READERS),
                references=references)


DISPLAY_READERS = {
    '_Menu_InitDisplayMode': ('menu', 0x3b10, 4),
    '_Game_InitResources': ('platform', 0x17ea0, 8),
    '_Game_SetDisplayResolution': ('platform', 0x18500, 12),
    '_Race_LoadTrackAssets': ('race', 0x18dd0, 4),
    '_Race_ConfigureScreenResolution': ('race', 0x3dea0, 12),
    '_Gfx_SurfaceOpenNative': ('surface', 0x5b740, 22),
    '_Gfx_SurfaceRebuildNative': ('surface', 0x5bd70, 13),
}
MODE_FIELDS = ('_g_nativeSurfaceWidth', '_g_nativeSurfaceHeight',
               '_g_nativeSurfaceBitDepth', '_g_nativeBackbufferCount')


def mode_references(image, start, readers):
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    from capstone.x86 import X86_OP_MEM
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    end = start + 160
    entries = {}
    for site in relocated_operands(image):
        address = image.get_dword_at_rva(site)
        if start <= address < start + 8 or start + 136 <= address < end:
            entries[site] = address - start
    result = {}
    for name, (rva, size) in readers.items():
        fields = []
        for ins in decoder.disasm(image.get_data(rva, size), rva):
            slot = ins.address + ins.disp_offset
            if ins.disp_size != 4 or slot not in entries:
                continue
            offset = entries.pop(slot)
            # A mode field is a direct dword lvalue in the game. Record the
            # field and its access direction even in the unfinished open routine.
            matches = [op for op in ins.operands if op.type == X86_OP_MEM and
                       op.mem.disp == start+offset and not op.mem.base and not op.mem.index]
            if (offset not in (144, 148, 152, 156) or len(matches) != 1 or
                    matches[0].size != 4 or not matches[0].access):
                raise ValueError('Invalid access to a display-mode field')
            fields.append((offset, matches[0].access))
        if len(fields) != DISPLAY_READERS[name][2]:
            raise ValueError('Missing display-mode field reference: ' + name)
        result[name] = fields
    if entries:
        raise ValueError('Unexpected reference to the versions or display-mode fields')
    return result


def verify_display_mode(original, linked, symbols, objects):
    from matching_core import Coff
    from windows_debug import FPO, debug_overlay
    before = pefile.PE(data=original)
    after = pefile.PE(data=linked)
    original_va = TIMER_VA-8
    anchors = {'_g_inputVersion': ('input.obj', 0),
               '_Ignition_InputTimerState': ('input_timer_state.obj', 8),
               '_g_fontVersion': ('font.obj', 104),
               '_g_surfaceVersion': ('surface.obj', 136)}
    anchors.update({name: ('surface.obj', 144+4*i) for i, name in enumerate(MODE_FIELDS)})
    placements = set()
    for name, (owner, offset) in anchors.items():
        row = symbols.get(name)
        if not row or row['function'] or row['owner'] != owner:
            raise ValueError('Missing display-mode data owner: ' + name)
        placements.add(row['address'] - offset)
    if len(placements) != 1:
        raise ValueError('Display-mode defaults or version spacing differs')
    first, = placements
    expected = stored(before, original_va, 160, b'.data')
    if (expected[:8] != b'1.00.0\0\0' or expected[136:144] != b'1.01.0\0\0' or
            struct.unpack_from('<4I', expected, 144) != (640, 480, 8, 1) or
            stored(after, first, 160, b'.data') != expected):
        raise ValueError('Display-mode versions or initialized values differ')
    for image, base in ((before, original_va), (after, first)):
        for block in image.DIRECTORY_ENTRY_BASERELOC:
            for entry in block.entries:
                address = image.OPTIONAL_HEADER.ImageBase + entry.rva
                if entry.type and base-3 <= address < base+160:
                    raise ValueError('Unexpected relocation in writable input/display span')
    frames = {rv: size for rv, size, *_ in FPO.iter_unpack(debug_overlay(original)[2])}
    origins, placed = {}, {}
    for name, (owner, rv, _) in DISPLAY_READERS.items():
        src = 'decomp/src/' + owner + '.c'
        size = len(Coff(objects[src].read_bytes()).function(name)[0])
        row = symbols.get(name)
        if not row or rv not in frames:
            raise ValueError('Missing authenticated or linked display-mode reader: ' + name)
        placement(after, name, row, size, owner+'.obj')
        origins[name] = (rv, frames[rv])
        placed[name] = (row['address']-after.OPTIONAL_HEADER.ImageBase, size)
    refs = mode_references(before, original_va, origins)
    if mode_references(after, first, placed) != refs:
        raise ValueError('Display-mode field, access direction or reader order differs')
    return dict(original_va=original_va, linked_va=first, initialized_bytes=160,
                version_strings=2, mode_fields=4, readers=len(refs),
                references=sum(len(rows) for rows in refs.values()))
