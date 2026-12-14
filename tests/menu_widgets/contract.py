"""Compare live menu widget reads, sprite requests and handle replacement."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

REFRESH, TRANSITION, DISPATCH = 0x411b40, 0x411640, 0x456d40
REFRESH_SHA = 'cf89dd640497ece7f1d19d8688b52d635626065fa8463bec38404795a51dd04a'
TRANSITION_SHA = '8c8a0961dcda67d691f9880bb39fb5076931fa254b330033cbc5ce97c4cf86be'
STATE, HANDLES, REQUEST, HOOK = 0x4c4fc8, 0x4c4cb0, 0x4c5110, 0x50ebc0
PAGE, ITEMS, VISUALS, EDITOR, VALUE, ALT, CALLBACK, END = [0x710000 + 512 * i for i in range(8)]


class WidgetOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, REFRESH, 627, REFRESH_SHA, TRANSITION, 0x41191a, 792, TRANSITION_SHA)
        self.bindings = dict(_g_menuPageRuntime=STATE, _g_menuVehicleSpriteTable=HANDLES)
        self.targets = dict(_Gfx_HandleOpDispatch=DISPATCH)
        for address, size in ((STATE, 882), (HANDLES, 400)):
            assert self.image[address - BASE:address - BASE + size] == bytes(size)
        assert digest(self.image[DISPATCH - BASE:DISPATCH - BASE + 20]) == (
            'f76b5ff746f37d91b851c1a25161196baa69ffe94b4bfe1250a607da04aa97bc')

    def observe(self, code, mode, path='primary', selected=1, enabled=1, width=3, height=5):
        caller = mode == 'page'
        index = {'negative': -1, 'outside': 2, 'early-fault': -1, 'last': 49}.get(mode, 0)
        secondary = 0 if path == 'primary' else 0x1234
        args = (0,) if caller else (index, secondary, selected)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, 4096)
        if caller and code is not None:
            for site in (0x41192b, 0x411939):
                disp, = struct.unpack('<i', e.mem_read(site + 1, 4))
                assert site + 5 + disp == REFRESH
                e.mem_write(site + 1, words(CANDIDATE - site - 5))
        e.mem_write(HOOK, words(CALLBACK))
        e.mem_write(STATE + 0x2d0, words(PAGE, 0))
        e.mem_write(STATE + 0x104, words(0, 320, 200))
        e.mem_write(REQUEST, words(*range(111, 119)))
        e.mem_write(HANDLES, words(*range(100, 200)))
        items = PAGE if mode == 'early-fault' else ITEMS
        count = 50 if mode == 'last' else 2 if caller else 1
        e.mem_write(PAGE + 12, words(count, items))
        item = items + index * 28
        numeric = path == 'numeric' or caller or mode == 'disabled-number'
        editor = path == 'editor'
        base = {'null': 0, 'bad-base': PAGE + 4096}.get(mode, VISUALS)
        if mode != 'early-fault':
            data = words(VALUE if numeric else 0, -2, 1, base) + struct.pack(
                '<hIIh', 0, 0, EDITOR if editor and mode != 'no-editor' else 0, enabled)
            e.mem_write(item, data)
            if caller:
                e.mem_write(item + 28, data)
        e.mem_write(VALUE, words(-1))
        e.mem_write(EDITOR, words(0 if mode == 'no-visual' else base))
        for i in range(20):
            for addr in (VISUALS, ALT):
                picture = 0 if mode == 'no-picture' else addr + i
                e.mem_write(addr + i * 24, words(picture, 0) + struct.pack('<hhh', width, height, i - 10))
        if mode == 'alias':
            # First width store redirects the next visual lookup via item+12.
            e.mem_write(PAGE + 16, words(REQUEST - 8))
            e.mem_write(REQUEST + 4, words(VISUALS))
            e.mem_write(REQUEST + 18, words(1))
            e.mem_write(VISUALS + 8, struct.pack('<h', -1))
            e.mem_write(STATE + 0x108, words(ALT))
        trace, requests = [], []

        def service(uc, pc, size, opaque):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b = struct.unpack('<II', uc.mem_read(sp + 4, 8))
            assert a == REQUEST
            requests.append((b, struct.unpack('<8I', uc.mem_read(a, 32))))
            trace.append(('dispatch', *requests[-1]))
            uc.reg_write(UC_X86_REG_EAX, 0 if mode == 'zero' else b + 1000)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & ((1 << (size * 8)) - 1)))
            if mode == 'redirect' and op == 'write' and address == REQUEST + 4:
                uc.mem_write(EDITOR if editor else item + 12, words(ALT))
            if mode == 'clear' and op == 'write' and address == REQUEST + 24:
                uc.mem_write(EDITOR if editor else item + 12, words(0))

        for start, end in ((HANDLES, STATE + 0x371), (PAGE, PAGE + 4095), (HOOK, HOOK + 3)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)
        e.hook_add(UC_HOOK_CODE, service, begin=CALLBACK, end=CALLBACK)
        entry = TRANSITION if caller else REFRESH if code is None else CANDIDATE
        faults = execute(e, entry, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert bool(faults) == (mode in ('early-fault', 'bad-base', 'clear')), (mode, path, faults)
            if caller:
                assert [b for b, r in requests] == [100, 101, 102, 103]
            elif mode in ('negative', 'outside', 'null'):
                assert not result and not requests
            elif mode in ('no-picture', 'no-editor', 'no-visual'):
                assert result == 1 and not requests
            elif not faults:
                assert result == 1 and len(requests) == 1
                old, packet = requests[0]
                slot = (selected ^ 1) + (0 if enabled else 10 if numeric else 2)
                if secondary:
                    slot = 0 if editor else slot + 4
                expected = (ALT if mode in ('redirect', 'alias') else VISUALS) + slot
                assert packet[4] == expected and packet[5] == (slot - 10) & 0xffffffff
                assert packet[6:] == (0, 0)
                if mode != 'alias':
                    assert packet[0] == 111 and packet[3] == 114
                    assert packet[1] == (320 if width < int(bool(secondary)) else width)
                    assert packet[2] == (200 if height < int(bool(secondary)) else height)
                assert read_word(e, HANDLES + 8 * index + 4 * bool(secondary)) == (0 if mode == 'zero' else old + 1000)
        return dict(final=dict(result=result, faults=faults, requests=requests,
                               globals=digest(e.mem_read(HANDLES, 0x690)),
                               arena=digest(e.mem_read(PAGE, 4096))), accesses=trace)

    def compare(self, variants):
        paths = ('primary', 'numeric', 'editor')
        cases = [('draw', path, selected, enabled, w, h) for path in paths for selected in (0, 1, 2)
                 for enabled in (0, 1) for w, h in ((0, 0), (-1, 50), (10, -32768), (17, 24))]
        cases += [(mode, path) for mode in ('zero', 'redirect', 'clear', 'no-picture', 'bad-base') for path in paths]
        cases += [('disabled-number', 'primary', 0, 0), ('page',), ('null',), ('negative',), ('outside',),
                  ('early-fault',), ('alias',), ('no-editor', 'editor'), ('no-visual', 'editor'), ('last',)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]


ELEMENT, DRAW, SPRITE, FONT = 0x411960, 0x410af0, 0x411b10, 0x456660
LOOKUP, GAME = 0x63f2d8, 0x525e64
ELEMENT_SHA = '9e4645a1d5447aef588d80f7b27250287d69ae48a7149a9ffef8b4c4c4c0549e'
DRAW_SHA = '8cd04e197c8afb5a1a6c3d5d5ab04f14fb4b435da914faf6ebe948335c680d81'


class DrawOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ELEMENT, 419, ELEMENT_SHA, DRAW, 0x410b5e, 556, DRAW_SHA)
        self.bindings = dict(_g_menuPageRuntime=STATE, _g_spriteRenderLookup=LOOKUP, _g_pGameColorLookup=GAME)
        self.targets = dict(_Menu_DrawSpriteAlt=SPRITE, _Font_DrawText=FONT)

    def observe(self, code, mode, scale=1, center=1, width=320, height=200):
        caller = mode == 'page'
        args = () if caller else (0 if mode == 'null' else VISUALS, 0x456)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, 4096)
        if caller and code is not None:
            for site in (0x410b95, 0x410c1d, 0x410cf2):
                disp, = struct.unpack('<i', e.mem_read(site + 1, 4))
                assert site + 5 + disp == ELEMENT
                e.mem_write(site + 1, words(CANDIDATE - site - 5))
        e.mem_write(STATE + 0x2d0, words(PAGE))
        e.mem_write(STATE + 0x108, words(width, height))
        e.mem_write(STATE + 0x130, words(PAGE + 4096 if mode == 'fault' else VALUE + 4, center, scale))
        e.mem_write(PAGE + 12, words(1, ITEMS))
        e.mem_write(ITEMS, words(EDITOR, 0, 0, VISUALS, 0, 0, 0x10000))
        e.mem_write(HANDLES, words(0x456, 0x789))
        e.mem_write(VALUE, words(17, 11, 19))
        e.mem_write(LOOKUP, words(0x1111))
        e.mem_write(GAME, words(0x2222))
        picture = 0 if mode in ('text', 'empty') else 1
        text = 0 if mode in ('sprite', 'empty') else ALT
        visual = struct.pack('<IhhhhhIhhh', picture, 320, -240, 10, 20, 0, text, -32768, 32767,
                             0 if mode == 'fault' else -1)
        e.mem_write(VISUALS, visual)
        e.mem_write(VISUALS + 48, visual)
        trace, calls = [], []

        def service(uc, pc, size, opaque):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b, c, d = struct.unpack('<4I', uc.mem_read(sp + 4, 16))
            if pc == SPRITE:
                calls.append(('sprite', a, b, c, read_word(uc, LOOKUP)))
                if mode == 'redirect':
                    uc.mem_write(VISUALS + 14, words(ALT + 32))
                    uc.mem_write(STATE + 0x138, words(not scale))
                    uc.mem_write(LOOKUP, words(0x3333))
                    uc.mem_write(GAME, words(0x4444))
                if mode == 'clear':
                    uc.mem_write(VISUALS + 14, words(0))
            else:
                calls.append(('text', a, b, c, d, read_word(uc, LOOKUP)))
                uc.mem_write(LOOKUP, words(0x5555))
            trace.append(calls[-1])
            uc.reg_write(UC_X86_REG_EAX, 0xdeadbeef)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))

        for start, end in ((HANDLES, STATE + 0x371), (PAGE, PAGE + 4095), (GAME, GAME + 3), (LOOKUP, LOOKUP + 3)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)
        for pc in self.targets.values():
            e.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
        entry = DRAW if caller else ELEMENT if code is None else CANDIDATE
        faults = execute(e, entry, args)
        lookup = read_word(e, LOOKUP)
        result = e.reg_read(UC_X86_REG_EAX) if caller else None
        if code is None:
            assert bool(faults) == (mode == 'fault')
            if mode == 'fault':
                assert lookup == 0x2222
            elif mode == 'redirect':
                assert lookup == 0x3333 and calls[-1][1:3] == (ALT + 32, 17) and calls[-1][-1] == 0x4444
            else:
                assert lookup == 0x1111
            if mode in ('null', 'empty'):
                assert not calls
            if caller:
                assert result == 1 and calls[0] == calls[2] and calls[1] == calls[3]
                assert calls[0] == ('sprite', 0x456, 192, 80, 0x1111)
                assert calls[1] == ('text', ALT, 17, (-3276 + 160) & 0xffffffff, 2730 + 100, 0x2222)
        return dict(final=dict(result=result, faults=faults, calls=calls, lookup=lookup,
                               globals=digest(e.mem_read(HANDLES, 0x690)), arena=digest(e.mem_read(PAGE, 4096))),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode, scale, center, width, height) for mode in ('both', 'sprite', 'text', 'redirect')
                 for scale in (0, 1, -1) for center in (0, 1, -3)
                 for width, height in ((320, 200), (641, -481), (-2147483648, 2147483647))]
        cases += [('empty',), ('null',), ('clear',), ('fault', 0), ('fault', 1), ('page',)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
