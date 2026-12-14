"""Compare the Windows menu page walk, visual selection and cursor timing."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, STOP, OriginalImage, digest, execute, read_word, row, words

DRAW, BACKGROUND, ELEMENT = 0x410af0, 0x40b820, 0x411960
DRAW_SHA = '8cd04e197c8afb5a1a6c3d5d5ab04f14fb4b435da914faf6ebe948335c680d81'
BACKGROUND_SHA = '62c71f202c6c2c83b2848e02c6ffb4eb8d280484d8b3de2ad439217392fd4233'
STATE, HANDLES, MODE, KEYS, TIME = 0x4c4fc8, 0x4c4cb0, 0x4c4e58, 0x493320, 0x49373c
PAGE, ITEMS, VISUALS, EDITOR, VALUE, TEXT, NEXT, ALT = [0x710000 + 512 * i for i in range(8)]


class PageOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, DRAW, 556, DRAW_SHA, BACKGROUND, 0x40bbe5, 2481, BACKGROUND_SHA)
        self.bindings = dict(_g_menuPageRuntime=STATE, _g_menuVehicleSpriteTable=HANDLES,
                             _g_menuVehicleState4c4e58=MODE, _g_menuKeyNames=KEYS, _g_nativeLastFrameTime=TIME)
        self.targets = dict(_Menu_DrawWidgetElement=ELEMENT)
        assert digest(self.image[KEYS - BASE:KEYS - BASE + 1024]) == (
            '77aae4ff3c7017a4221827154c23080c8f67a6dd6d2ea1671ae41030cef3f294')

    def observe(self, code, mode, selection=0, editing=0, period=0, frame=0):
        caller = mode == 'background'
        e = self.mapped((), code, caller)
        e.mem_map(PAGE, 4096)
        e.mem_map(0x720000, 65536)
        e.mem_write(0x4be8b8, words(0x720000))
        e.mem_write(STATE + 0x358, words(ALT))
        e.mem_write(STATE + 0x2d0, words(PAGE))
        e.mem_write(STATE + 0x104, words(selection))
        e.mem_write(STATE + 0x174, words(255 if mode == 'spill' else 2))
        e.mem_write(STATE, b'AB!\0')
        e.mem_write(STATE + 256, words(0xa5a5a5a5))
        e.mem_write(MODE, words(editing))
        e.mem_write(TIME, words(frame))
        count = {'empty': 0, 'negative': -1, 'pair': 2, 'shorten': 2}.get(mode, 1)
        e.mem_write(PAGE + 12, words(count, ITEMS))
        e.mem_write(NEXT + 12, words(1, ITEMS + 28))
        numeric = mode in ('number', 'disabled', 'pair', 'null', 'redirect', 'background')
        editor = mode not in ('number', 'disabled', 'null', 'background')
        e.mem_write(HANDLES, words(50, 51, 52, 53))
        e.mem_write(VALUE, words(-1))
        e.mem_write(TEXT, b'\xc1\0')
        e.mem_write(ITEMS, words(VALUE if numeric else 0, -2, 1, 0 if mode == 'null' else VISUALS) +
                    struct.pack('<hIIh', 0, 0, EDITOR if editor else 0, mode != 'disabled'))
        e.mem_write(ITEMS + 28, words(0, 0, 0, VISUALS + 120) + struct.pack('<hIIh', 0, 0, EDITOR, 1))
        e.mem_write(EDITOR, struct.pack('<IIhhhhBBhh', VISUALS + 96, TEXT, -17, 13, 8, 9, 90, 95,
                                        period, 3 if mode == 'key' else 2))
        trace, draws, interrupts = [], [], []

        def call(uc, pc, size, opaque):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b = struct.unpack('<II', uc.mem_read(sp + 4, 8))
            if pc == ELEMENT:
                if PAGE <= a < PAGE + 4096:
                    draws.append(('picture', a, b))
                else:
                    # Only these fields of the temporary visual reach the child.
                    picture = read_word(uc, a)
                    fields = struct.unpack('<Ihhh', uc.mem_read(a + 14, 10))
                    draws.append(('label', b, picture, *fields))
                trace.append(draws[-1])
                if len(draws) == 1:
                    if mode == 'redirect':
                        uc.mem_write(STATE + 0x2d0, words(NEXT))
                    if mode == 'select':
                        uc.mem_write(STATE + 0x104, words(0))
                    if mode == 'shorten':
                        uc.mem_write(PAGE + 12, words(1))
                    if mode == 'number':
                        uc.mem_write(HANDLES, words(99))
            else:
                trace.append(('background', pc))
            uc.reg_write(UC_X86_REG_EAX, 1)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))

        def interrupt(uc, number, opaque):
            interrupts.append(number)
            uc.emu_stop()

        for start, end in ((HANDLES, STATE + 0x371), (PAGE, PAGE + 4095), (KEYS, TIME + 3)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)
        for address in (ELEMENT, 0x403e70, 0x456cc0, 0x4010f0, 0x401190):
            e.hook_add(UC_HOOK_CODE, call, begin=address, end=address)
        entry = BACKGROUND if caller else DRAW if code is None else CANDIDATE
        if mode == 'divide':
            e.hook_add(UC_HOOK_INTR, interrupt)
            e.emu_start(entry, STOP, count=1000)
            assert interrupts == [0]
            result = None
        else:
            assert not execute(e, entry)
            result = None if caller else e.reg_read(UC_X86_REG_EAX)
        if code is None and not interrupts:
            assert caller or result == 1
            if numeric and mode != 'redirect':
                slot = (selection != 0) + (10 if mode == 'disabled' else 0)
                assert len(draws) >= 2 or mode == 'null'
                if mode != 'null':
                    assert draws[0] == ('picture', VISUALS + 24 * slot, 50)
                    assert draws[1] == ('picture', VISUALS + 24 * (slot + 4), 99 if mode == 'number' else 50)
            if mode == 'key':
                text = STATE if not selection and editing else read_word(e, KEYS + 0xc1 * 4)
                assert draws[-1] == ('label', 0, 0, text, -17, 13, 9 if selection else 8)
            if mode == 'cursor':
                rem = (abs(frame) % abs(period)) * (-1 if frame < 0 else 1) if period else 0
                visible = not period or rem < int(period / 2)
                assert e.mem_read(STATE + 2, 2) == (b'_\0' if visible else b'\0\0')
            if mode == 'spill':
                assert e.mem_read(STATE + 255, 2) == b'_\0'
                assert read_word(e, STATE + 256) == 0xa5a5a500
            if mode == 'select':
                assert draws[-1] == ('label', 0, 0, STATE, -17, 13, 9)
        return dict(final=dict(result=result, draws=draws, interrupts=interrupts,
                               state=digest(e.mem_read(HANDLES, 0x690)), arena=digest(e.mem_read(PAGE, 4096))),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode, selection, edit) for mode in ('number', 'disabled', 'key', 'pair', 'redirect')
                 for selection in (0, 1, 7) for edit in (0, 1)]
        cases += [('cursor', 0, 1, period, frame) for period in (0, 1, -1, 5, -6, 32767, -32768)
                  for frame in (-1025, -1, 0, 1, 2, 5, 2147483647)]
        cases += [('divide', 0, 1, -1, -2147483648), ('background',), ('spill',), ('select', 1, 1),
                  ('null',), ('empty',), ('negative',), ('shorten',)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
