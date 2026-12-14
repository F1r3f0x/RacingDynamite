"""Compare the installed DirectDraw shutdown callback with the original."""

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, execute, read_word, row, words
from windows_tracking import load_target

ENTRY, DISPATCH, SURFACE_SLOT, SPRITE_SLOT = 0x45C060, 0x456BF0, 0x50EB74, 0x50EBA4
PRIMARY, TYPE1, TYPE2 = 0x50E778, 0x50E688, 0x50E7A8
RECORDS = (PRIMARY, *(TYPE1 + i * 48 for i in range(5)), *(TYPE2 + i * 48 for i in range(20)))
FULLSCREEN, CLIPPER, PALETTE, DRAW = 0x493728, 0x4BAC8C, 0x512448, 0x512C50
CELLS = (FULLSCREEN, CLIPPER, PALETTE, DRAW)
ARENA, RELEASE, SPRITE, VTABLE, GUARD = 0x700000, 0x700030, 0x700040, 0x700100, 0x701000
OBJECTS = tuple(ARENA + 0x200 + i * 8 for i in range(30))
DATA = dict(_g_nativePrimarySurface=PRIMARY, _g_nativeType1Surfaces=TYPE1, _g_nativeType2Surfaces=TYPE2,
            _g_nativeFullscreen=FULLSCREEN, _g_nativeSurfaceState=CLIPPER,
            _g_nativePalette=PALETTE, _g_nativeDirectDraw=DRAW)


def observe(pe, code, fullscreen, present, change, use_dispatch):
    engine = Uc(UC_ARCH_X86, UC_MODE_32)
    engine.mem_map(BASE, pe.OPTIONAL_HEADER.SizeOfImage)
    engine.mem_write(BASE, pe.get_memory_mapped_image())
    engine.mem_map(STACK & ~4095, 4096)
    engine.mem_write(STACK, words(STOP))
    engine.reg_write(UC_X86_REG_ESP, STACK)
    engine.reg_write(UC_X86_REG_EFLAGS, 0x202)
    for register, value in zip(PRESERVED, VALUES):
        engine.reg_write(register, value)
    engine.mem_map(ARENA, 4096)
    if code is not None:
        engine.mem_map(CANDIDATE, 4096)
        engine.mem_write(CANDIDATE, code)
    engine.mem_write(SURFACE_SLOT, words(ENTRY if code is None else CANDIDATE))
    engine.mem_write(SPRITE_SLOT, words(SPRITE))
    for address in OBJECTS:
        engine.mem_write(address, words(VTABLE))
    engine.mem_write(RELEASE, b'\xc2\x04\0')
    engine.mem_write(SPRITE, b'\xc3')
    engine.mem_write(VTABLE + 8, words(RELEASE))
    for index, address in enumerate(RECORDS):
        interface = OBJECTS[index] if index in present else 0
        if change == 'bad-interface' and index == 25:
            interface = GUARD
        engine.mem_write(address, words(7 if index % 2 else 0, 59, *range(2, 11), interface))
    for index, cell in enumerate(CELLS):
        value = fullscreen if index == 0 else OBJECTS[25 + index]
        if change == 'no-globals' and index:
            value = 0
        engine.mem_write(cell, words(value))
    events = []

    def callback(uc, address, width, data):
        if address == SPRITE:
            events.append(('sprite-shutdown',))
            uc.reg_write(UC_X86_REG_EAX, 77)
            return
        obj = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
        index = OBJECTS.index(obj)
        events.append(('release', index))
        if index == 26 and change == 'clipper-switches-fullscreen':
            uc.mem_write(FULLSCREEN, words(-1))
        if index == 0 and change == 'primary-switches-fullscreen':
            uc.mem_write(FULLSCREEN, words(-1))
        if index == 25 and change == 'last-switches-to-windowed':
            uc.mem_write(FULLSCREEN, words(0))
        if index == 27 and change == 'palette-replaces-draw':
            uc.mem_write(DRAW, words(OBJECTS[29]))
        uc.reg_write(UC_X86_REG_EAX, 0xDEADBEEF)

    def access(uc, kind, address, width, value, op):
        if op == 'read':
            value = read_word(uc, address)
        events.append((op, address, width, value & 0xFFFFFFFF))

    for address in (RELEASE, SPRITE):
        engine.hook_add(UC_HOOK_CODE, callback, begin=address, end=address)
    intervals = [(TYPE1, TYPE2 + 20 * 48 - 1), *((cell, cell + 3) for cell in CELLS)]
    for hook, op in ((UC_HOOK_MEM_READ, 'read'), (UC_HOOK_MEM_WRITE, 'write')):
        for begin, end in intervals:
            engine.hook_add(hook, access, op, begin=begin, end=end)
    faults = execute(engine, DISPATCH if use_dispatch else (ENTRY if code is None else CANDIDATE))
    result = engine.reg_read(UC_X86_REG_EAX) if not faults else None
    return dict(final=dict(result=result, faults=faults, globals=[read_word(engine, cell) for cell in CELLS],
                           records=digest(engine.mem_read(TYPE1, TYPE2 + 20 * 48 - TYPE1))), accesses=events)


class ShutdownOracle:
    def __init__(self, root):
        self.target, original = load_target(root)
        self.pe = pefile.PE(data=original)
        assert self.pe.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(self.pe.get_data(ENTRY - BASE, 229)) == '60b2e80bfcaf2f7199f8b91e331b6ee717b18925e975d0845d2196fbcfc90090'
        assert digest(self.pe.get_data(DISPATCH - BASE, 19)) == '12f76bae9f55a6539d23baf465bf52e0b2450cf8cc41121eb16f100448679412'

    def compare(self, bodies):
        cases = [(mode, (0, 5, 6, 25), 'ordinary', True) for mode in (0, 1, -1, 2)]
        cases += [(0, (0, 5, 6, 25), label, True) for label in
                  ('clipper-switches-fullscreen', 'primary-switches-fullscreen', 'bad-interface', 'no-globals')]
        cases += [(1, (0, 5, 6, 25), label, True) for label in
                  ('last-switches-to-windowed', 'palette-replaces-draw')]
        cases += [(0, (index,), 'no-globals', False) for index in range(26)]
        results = []
        for args in cases:
            expected = observe(self.pe, None, *args)
            mode, present, change, dispatch = args
            if change == 'bad-interface':
                assert len(expected['final']['faults']) == 1 and expected['final']['faults'][0][1:] == (GUARD, 4)
            else:
                assert not expected['final']['faults'] and expected['final']['result'] == (77 if dispatch else 1)
            if change == 'clipper-switches-fullscreen':
                releases = [event[1] for event in expected['accesses'] if event[0] == 'release']
                assert releases == [26, 6, 25, 27, 28]
            name = f'{mode}:{present}:{change}:{dispatch}'
            results.append(row(name, expected, {kind: observe(self.pe, code, *args) for kind, code in bodies.items()}))
        return results
