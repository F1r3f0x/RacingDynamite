"""Verify complete native race setup owners, their frames and writable error text."""
from dataclasses import dataclass
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

from matching_core import compare_function, sha
from windows_debug import FPO, bind_compiler_frame, debug_overlay

RESET, AI, BOUNDS, WEATHER, TORQUE = ('_Race_ResetState', '_Race_SetupAiOpponents', '_Race_UpdateWeatherBounds',
                                      '_Race_InitWeather', '_Race_BuildTorqueCurve')


@dataclass(frozen=True)
class Routine:
    source: str
    rva: int
    size: int
    locals: int
    arguments: int
    saved: tuple
    prologue: int


SAVED = ('ebx', 'esi', 'edi', 'ebp')
REGIONS = {
    RESET: Routine('decomp/src/race_state_reset.c', 0x1fe60, 556, 0, 0, SAVED[:3], 15),
    AI: Routine('decomp/src/race_ai_setup.c', 0x196a0, 547, 12, 0, SAVED, 16),
    BOUNDS: Routine('decomp/src/race_weather_bounds.c', 0x34580, 703, 0, 0, ('ebx',), 6),
    WEATHER: Routine('decomp/src/weather_init.c', 0x1cea0, 740, 0, 0, SAVED, 22),
    TORQUE: Routine('decomp/src/race_torque_builder.c', 0x11dc0, 734, 19, 9, SAVED, 14),
}
SOURCES = frozenset(r.source for r in REGIONS.values())
TEXT_SYMBOL, TEXT_RVA, TEXT_SIZE = '_g_weatherErrorText', 0x98f78, 84
TEXT = (b'Error, does not support more than 2 cameras!!!\n\0',
        b'Error while creating the weather\0')
TEXT_BYTES = TEXT[0] + TEXT[1] + b'\0' * 3
TEXT_SOURCE = REGIONS[WEATHER].source
RETIRED = frozenset({'??_C@_0CB@KFAH@Error?5while?5creating?5the?5weather@',
                     '??_C@_0DA@EIIG@Error?0?5does?5not?5support?5more?5tha@'})
DATA_MASK = 0xe00000e0


def require_scope(objects, expected):
    active = bool(SOURCES.intersection(objects))
    if active and (not SOURCES.issubset(objects) or
                   any((r.source, name) not in expected for name, r in REGIONS.items())):
        raise ValueError('Setup checks require all five complete native source owners')
    return active


def frame_fields(symbol):
    r = REGIONS[symbol]
    flags = r.prologue | (len(r.saved) << 8) | (int('ebp' in r.saved) << 12)
    return (0, r.size, r.locals, r.arguments, flags)


def original_frame(symbol, code, va, addresses):
    r = REGIONS[symbol]
    ins = list(Cs(CS_ARCH_X86, CS_MODE_32).disasm(code, va))
    ops = [(i.mnemonic, i.op_str) for i in ins]
    def memory(name, offset=0):
        return f'dword ptr [{addresses[name] + offset:#x}]'
    restore = [('pop', register) for register in reversed(r.saved)]
    if symbol == RESET:
        prologue = [('push', 'ebx'), ('xor', 'eax, eax'), ('push', 'esi'),
                    ('mov', memory('_g_raceActiveRacerCount') + ', eax'), ('push', 'edi'),
                    ('mov', memory('_g_raceCountdownClearedFlag') + ', eax')]
        epilogues = [
            [('mov', memory('_g_joystickDevices', 4) + ', 1'),
             ('mov', memory('_g_joystickDevices', 72) + ', 0'), *restore, ('ret', '')],
            [('mov', 'eax, 1'), ('pop', 'edi'), ('pop', 'esi'),
             ('mov', memory('_g_joystickDevices', 4) + ', eax'), ('pop', 'ebx'),
             ('mov', memory('_g_joystickDevices', 72) + ', eax'), ('ret', '')],
        ]
    elif symbol == AI:
        prologue = [('sub', 'esp, 0x30'), ('xor', 'ecx, ecx'),
                    ('mov', 'eax, ' + memory('_g_NumRacers')), ('cmp', 'eax, ecx'),
                    *(('push', register) for register in r.saved)]
        epilogues = [[*restore, ('add', 'esp, 0x30'), ('ret', '')]]
    elif symbol == BOUNDS:
        prologue = [('push', 'ebx'), ('mov', 'eax, ' + memory('_g_WeatherType'))]
        epilogues = [[('mov', memory('_g_WeatherActive', offset) + ', 0'),
                      *restore, ('ret', '')] for offset in (0, 4)]
    elif symbol == WEATHER:
        prologue = [('push', 'ebx'), ('xor', 'eax, eax'), ('push', 'esi'),
                    ('mov', 'ecx, ' + memory('_g_CurrentTrackIndex')), ('push', 'edi'),
                    ('mov', memory('_g_weatherTick') + ', eax'), ('push', 'ebp'),
                    ('mov', memory('_g_WeatherType') + ', eax')]
        epilogues = [[*restore, ('ret', '')]]
    else:
        prologue = [('mov', 'ecx, dword ptr [esp + 0x18]'), ('sub', 'esp, 0x4c'),
                    ('mov', 'eax, ecx'), ('nop', ''), *(('push', register) for register in r.saved)]
        epilogues = [[('mov', 'cx, word ptr [esp + 0x7c]'),
                      ('mov', 'edx, dword ptr [esp + 0x80]'), ('mov', 'eax, dword ptr [esp + 0x14]'),
                      ('pop', 'ebp'), ('mov', 'word ptr [edx + eax*2], cx'),
                      ('pop', 'edi'), ('pop', 'esi'), ('pop', 'ebx'), ('add', 'esp, 0x4c'), ('ret', '')]]
    exits = [i + 1 for i, op in enumerate(ops) if op == ('ret', '')]
    if (len(code) != r.size or sum(i.size for i in ins) != r.size or
            ops[:len(prologue)] != prologue or len(exits) != len(epilogues) or
            exits[-1] != len(ins) or any(ops[end-len(tail):end] != tail
                                       for end, tail in zip(exits, epilogues))):
        raise ValueError('Original setup entry/exit frame instructions differ: ' + symbol)
    if ins[len(prologue)-1].address + ins[len(prologue)-1].size - va != r.prologue:
        raise ValueError('Original setup prologue extent differs: ' + symbol)
    return frame_fields(symbol)


def bind_frames(raw, source, frames):
    expected = {n for n, r in REGIONS.items() if r.source == source}
    if not expected or set(frames) != expected:
        raise ValueError('Setup frame binding requires every complete source owner')
    for name in sorted(expected):
        r = REGIONS[name]
        if tuple(frames[name]) != frame_fields(name):
            raise ValueError('Setup frame differs from its checked native layout: ' + name)
        raw = bind_compiler_frame(raw, name, (0, r.size, 0, r.arguments, 0), frames[name])
    return raw


def verify_source(coff, source, original, addresses):
    image = pefile.PE(data=original, fast_load=True)
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    frames = {}
    for name, r in REGIONS.items():
        if r.source != source:
            continue
        va = image.OPTIONAL_HEADER.ImageBase + r.rva
        code = image.get_data(r.rva, r.size)
        body, refs = coff.function(name)
        if compare_function(code, body, va, refs, addresses)['state'] != 'relocation_match':
            raise ValueError('Setup frame requires complete matching body: ' + name)
        frame = original_frame(name, code, va, addresses)
        overlap = [x for x in records if x[0] < r.rva+r.size and r.rva < x[0]+x[1]]
        if overlap != [(r.rva, *frame[1:])]:
            raise ValueError('Original setup FPO fields differ: ' + name)
        frames[name] = frame
    bind_frames(coff.data, source, frames)
    return frames


def check_text_duplicates(coff, source):
    if any(s['section'] > 0 and s['name'] in RETIRED for s in coff.symbols.values()):
        raise ValueError('Retired pooled weather error text duplicates canonical backing')
    owners = [s for s in coff.symbols.values() if s['name'] == TEXT_SYMBOL and s['section'] > 0]
    if len(owners) != (1 if source == TEXT_SOURCE else 0):
        raise ValueError('Weather error text requires its sole complete source owner')
    for index, section in enumerate(coff.sections, 1):
        for needle, offset in zip(TEXT, (0, 48)):
            starts = [i for i in range(len(section['data'])) if section['data'].startswith(needle, i)]
            expected = ([owners[0]['value'] + offset] if owners and owners[0]['section'] == index else [])
            if starts != expected:
                raise ValueError('Duplicate or misplaced weather error text payload')


def verify_text_owner(coff, original, addresses):
    check_text_duplicates(coff, TEXT_SOURCE)
    image = pefile.PE(data=original, fast_load=True)
    if addresses.get(TEXT_SYMBOL) != image.OPTIONAL_HEADER.ImageBase + TEXT_RVA:
        raise ValueError('Weather error text correspondence differs')
    section = image.get_section_by_rva(TEXT_RVA)
    if (section is None or section.Characteristics & DATA_MASK != 0xc0000040 or
            image.get_data(TEXT_RVA, TEXT_SIZE) != TEXT_BYTES):
        raise ValueError('Original writable weather error text differs')
    definition = next(s for s in coff.symbols.values() if s['name'] == TEXT_SYMBOL and s['section'] > 0)
    output = coff.sections[definition['section']-1]
    if (definition['value'] != 0 or output['flags'] & DATA_MASK != 0xc0000040 or
            output['size'] != TEXT_SIZE or output['data'] != TEXT_BYTES or output['relocations']):
        raise ValueError('Complete writable weather error text contribution differs')
    code, refs = coff.function(WEATHER)
    if any(at < 0 or at+4 > len(code) for at, name, _ in refs if name == TEXT_SYMBOL):
        raise ValueError('Weather error text operand lies outside the complete body')
    sites = [(at, kind, struct.unpack_from('<I', code, at)[0])
             for at, name, kind in refs if name == TEXT_SYMBOL]
    if len(sites) != 3 or sorted((kind, addend) for _, kind, addend in sites) != [(6, 0), (6, 48), (6, 48)]:
        raise ValueError('Weather error text requires three native pointer operands')
    return dict(source=TEXT_SOURCE, data_va=hex(image.OPTIONAL_HEADER.ImageBase+TEXT_RVA),
                initialized_bytes=TEXT_SIZE, native_references=3, sha256=sha(TEXT_BYTES))


def verify_linked(original, linked, symbols):
    source = pefile.PE(data=original, fast_load=True)
    image = pefile.PE(data=linked, fast_load=True)
    rows = list(FPO.iter_unpack(debug_overlay(linked)[2]))
    result = {}
    for name, r in REGIONS.items():
        entry = symbols.get(name)
        if not entry or not entry['function'] or entry['owner'] != r.source.rsplit('/',1)[1][:-2]+'.obj':
            raise ValueError('Missing linked setup source owner: ' + name)
        rva = entry['address']-image.OPTIONAL_HEADER.ImageBase
        if [x for x in rows if x[0] < rva+r.size and rva < x[0]+x[1]] != [(rva, *frame_fields(name)[1:])]:
            raise ValueError('Linked setup native frame differs: ' + name)
        result[name] = dict(original_rva=r.rva, linked_rva=rva, bytes=r.size)
    entry = symbols.get(TEXT_SYMBOL)
    if not entry or entry['function'] or entry['owner'] != 'weather_init.obj':
        raise ValueError('Missing linked weather error text owner')
    rva = entry['address']-image.OPTIONAL_HEADER.ImageBase
    for pe, at in [(source, TEXT_RVA), (image, rva)]:
        section = pe.get_section_by_rva(at)
        if (section is None or section.Characteristics & DATA_MASK != 0xc0000040 or
                pe.get_data(at, TEXT_SIZE) != TEXT_BYTES):
            raise ValueError('Linked/original writable weather error text differs')
        pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_BASERELOC']])
        if any(e.type and at-3 <= e.rva < at+TEXT_SIZE
               for b in getattr(pe,'DIRECTORY_ENTRY_BASERELOC',[]) for e in b.entries):
            raise ValueError('Weather error text contains a pointer relocation')
    if any(name in symbols for name in RETIRED):
        raise ValueError('Linked retired pooled weather error text remains')
    result['weather_error_text'] = dict(original_rva=TEXT_RVA, linked_rva=rva, bytes=TEXT_SIZE)
    return result
