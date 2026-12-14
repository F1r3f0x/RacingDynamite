"""Check wrapped blit rectangles and the original BltFast receiver."""

import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, execute, row, words
from windows_tracking import load_target

ENTRY, WRAPPER, SLOT = 0x45C160, 0x456B30, 0x50EB7C
ARENA, GUARD = 0x700000, 0x701000
SOURCE, DESTINATION, RECEIVER, IMAGE, TABLE, BLTFAST = (
    ARENA + offset for offset in (0x100, 0x200, 0x300, 0x400, 0x500, 0x600))


def observe(pe, code, rect, target, states, layout, hresult):
    engine = Uc(UC_ARCH_X86, UC_MODE_32)
    engine.mem_map(BASE, pe.OPTIONAL_HEADER.SizeOfImage)
    engine.mem_write(BASE, pe.get_memory_mapped_image())
    engine.mem_map(ARENA, 4096)
    engine.mem_map(STACK & ~4095,4096)
    engine.mem_write(BLTFAST, b'\xc2\x18\0')
    engine.mem_write(RECEIVER, words(TABLE))
    engine.mem_write(TABLE + 0x1C, words(BLTFAST))
    if code is not None:
        engine.mem_map(CANDIDATE, 4096)
        engine.mem_write(CANDIDATE, code)
    entry = ENTRY if code is None else CANDIDATE
    engine.mem_write(SLOT, words(entry))

    use_dispatch=layout != 'rect-alias'
    src = GUARD if layout == 'source-fault' else SOURCE
    dst = STACK - 16 - 44 if layout == 'rect-alias' else DESTINATION
    if layout == 'inactive-source-invalid-destination':
        dst = GUARD
    if src != GUARD:
        engine.mem_write(src, words(states[0], *range(1, 11), IMAGE))
    if dst != GUARD:
        engine.mem_write(dst, words(states[1], *range(1, 11), GUARD if layout == 'vtable-fault' else RECEIVER))
    arguments = (src, *rect, dst, *target)
    engine.mem_write(STACK, words(STOP, *arguments))
    engine.reg_write(UC_X86_REG_ESP, STACK)
    engine.reg_write(UC_X86_REG_EFLAGS, 0x202)
    for register, value in zip(PRESERVED, VALUES):
        engine.reg_write(register, value)
    events = []

    def callback(uc, pc, size, user_data):
        stack = uc.reg_read(UC_X86_REG_ESP)
        receiver, x, y, image, rectangle, flags = struct.unpack('<6I', uc.mem_read(stack + 4, 24))
        rect_words = struct.unpack('<4I', uc.mem_read(rectangle, 16))
        events.append(('BltFast', receiver, x, y, image, rect_words, flags))
        uc.reg_write(UC_X86_REG_EAX, hresult)

    def accesses(uc, kind, address, size, value, direction):
        if direction == 'read':
            value = int.from_bytes(uc.mem_read(address, size), 'little')
        events.append((direction, address, size, value & 0xFFFFFFFF))

    engine.hook_add(UC_HOOK_CODE, callback, begin=BLTFAST, end=BLTFAST)
    ranges = [(SOURCE, TABLE + 0x1C)]
    if layout == 'rect-alias':
        ranges.append((dst, dst + 3))
    for start, end in ranges:
        for hook, op in ((UC_HOOK_MEM_READ, 'read'), (UC_HOOK_MEM_WRITE, 'write')):
            engine.hook_add(hook, accesses, op, begin=start, end=end)
    faults = execute(engine, WRAPPER if use_dispatch else entry, arguments)
    result = engine.reg_read(UC_X86_REG_EAX) if not faults else None
    if code is None and states[0] != 0 and states[1] != 0 and not faults:
        x, y, width, height = rect
        expected = tuple(i & 0xFFFFFFFF for i in (x, y, x + width, y + height))
        target_words = tuple(offset & 0xFFFFFFFF for offset in target)
        assert ('BltFast', RECEIVER, *target_words, IMAGE, expected, 16) in events
        assert result == int(hresult == 0)
    return dict(final=dict(result=result, faults=faults, calls=[event for event in events if event[0] == 'BltFast']),
                accesses=events)


class BlitOracle:
    def __init__(self, root):
        self.target, original = load_target(root)
        self.pe = pefile.PE(data=original)
        assert self.pe.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(self.pe.get_data(ENTRY - BASE, 108)) == 'e716f58cbe637634909a5de39555b22a4f99b391b14673f17879ecf036ccdde2'
        assert digest(self.pe.get_data(WRAPPER - BASE, 50)) == '299c846485b18251d0a57631f64aba15d902a277fc877bf5465eb08e5efa2689'

    def compare(self, bodies):
        rectangles = ((2, 3, 6, 8), (-8, -7, -5, -6), (0x7FFFFFFF, -0x80000000, 3, -2), (1, 2, 0, 0))
        cases = [(rect, (-7, 0x7FFFFFFF), (-1, 2), 'ordinary', hr)
                 for rect in rectangles for hr in (0, 1, 0x80004005)]
        cases += [
            ((0, 0, 0, 0), (0, 0), (0, 1), 'inactive-source-invalid-destination', 0),
            ((0, 0, 0, 0), (0, 0), (1, 0), 'ordinary', 0),
            ((0, 0, 0, 0), (0, 0), (1, 1), 'source-fault', 0),
            ((0, 0, 0, 0), (0, 0), (1, 1), 'vtable-fault', 0),
            ((RECEIVER, 3, 6, 7), (8, 9), (1, 1), 'rect-alias', 0),
        ]
        results = []
        for args in cases:
            expected = observe(self.pe, None, *args)
            _, _, states, layout, _ = args
            if layout.endswith('-fault'):
                assert len(expected['final']['faults']) == 1 and expected['final']['faults'][0][1:] == (GUARD, 4)
            elif 0 in states:
                assert expected['final'] == dict(result=0, faults=[], calls=[])
            results.append(row(':'.join(map(str, args)), expected,
                               {kind: observe(self.pe, code, *args) for kind, code in bodies.items()}))
        return results
