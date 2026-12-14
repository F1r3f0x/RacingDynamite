"""Compare the resource color cube helpers at the original Windows addresses."""

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_EFLAGS, UC_X86_REG_ESP

from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 OriginalImage, digest, execute, read_word, row, words)

CUBE, INIT, SEARCH = 0x463B00, 0x463B70, 0x463BC0
ROOT, CENTER = 0x4BACEC, 0x51B360
FIRST = CENTER - 299 * 4
DATA = {'_g_resourceSquareTable': ROOT}
INIT_DATA = dict(DATA, _g_resourceSquareSpan=FIRST)
PALETTE, TARGET, TABLE, ALTERNATE = 0x710100, 0x710600, 0x711800, 0x712800
UNMAPPED, OUTPUT = 0x713000, 0x760007
GRAY = bytes(i for i in range(256) for _ in range(3))
SQUARES = words(*(i * i for i in range(-299, 300)))
LIMITS = words(*([0x7F000000] * 599))


class CubeOracle(OriginalImage):
    def __init__(self, root, entry, size, expected, call):
        super().__init__(root, entry, size, expected, CUBE, call, 112,
                         'f10aeba547ba50932222140c1ef6e228f823d5e15b2877773338ab37756d14f8')
        assert self.image[ROOT - BASE:ROOT - BASE + 4] == words(0)
        assert self.image[FIRST - BASE:FIRST - BASE + len(SQUARES)] == bytes(len(SQUARES))

    def cube(self, code, palette):
        args = PALETTE, OUTPUT
        e = self.mapped(args, code, caller=True)
        e.mem_map(0x710000, 4096)
        e.mem_write(PALETTE, palette)
        e.mem_map(OUTPUT & ~4095, 0x9000)
        e.mem_write(OUTPUT - 1, b'\x67' + b'\xff' * 32768 + b'\x98')
        stores = bytearray()

        def store(uc, kind, address, width, value, user_data):
            assert width == 1 and address == OUTPUT + len(stores)
            stores.append(value & 255)

        e.hook_add(UC_HOOK_MEM_WRITE, store, begin=OUTPUT, end=OUTPUT + 32767)
        e.emu_start(CUBE, STOP, timeout=60000000)
        assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert e.mem_read(STACK, 12) == words(STOP, *args)
        assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES
        assert e.reg_read(UC_X86_REG_EFLAGS) & 0x400 == 0
        assert read_word(e, ROOT) == CENTER
        result = bytes(e.mem_read(OUTPUT - 1, 32770))
        assert result[0] == 0x67 and result[-1] == 0x98
        assert stores == result[1:-1]
        return result[1:-1]

    def caller(self, variants, palette):
        original = self.cube(None, palette)
        expected = bytes(((i // 1024 + (i // 32) % 32 + i % 32) * 8 + 1) // 3 for i in range(32768))
        assert original == (expected if palette == GRAY else bytes(32768))
        actual = {role: self.cube(variants[role], palette) for role in ('candidate', 'negative')}
        assert actual['candidate'] == original and actual['negative'] != original

        def summary(data):
            return dict(final=dict(cube_sha256=digest(data)), accesses=[('forward', OUTPUT, len(data), digest(data))])

        return row('cube-gray' if palette == GRAY else 'cube-black', summary(original),
                   {role: summary(data) for role, data in actual.items()})


class InitOracle(CubeOracle):
    def __init__(self, root):
        super().__init__(root, INIT, 66, 'cc1f73de321a91fd7833009c4328328482b2a615ac11d4933e26b73102b22c27',
                         0x463B07)

    def observe(self, code, mode):
        e = self.mapped((), code)
        e.mem_map(ALTERNATE - 2048, 4096)
        e.mem_write(FIRST - 4, b'\xa5' * (601 * 4))
        e.mem_write(ROOT, words(CENTER if mode == 'centered' else 0))
        changes = {'readback': (CENTER + 68, 0x12345678), 'redirect': (ROOT, ALTERNATE),
                   'fault': (ROOT, UNMAPPED)}
        trace = []
        pending = False

        def access(engine, kind, address, size, value, op):
            nonlocal pending
            if address != ROOT and not (FIRST - 4 <= address <= CENTER + 1200
                                       or ALTERNATE - 1200 <= address <= ALTERNATE + 1200):
                return
            if pending and address == ROOT and op == 'read':
                destination, replacement = changes[mode]
                engine.mem_write(destination, words(replacement))
                pending = False
            if op == 'write' and address == CENTER + 68 and mode in changes:
                pending = True
            trace.append((op, address, size, read_word(engine, address) if op == 'read' else value))

        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        faults = execute(e, CANDIDATE if code is not None else INIT)
        assert not pending
        assert read_word(e, FIRST - 4) == read_word(e, CENTER + 1200) == 0xA5A5A5A5
        if code is None:
            if mode == 'centered':
                assert trace == [('read', ROOT, 4, CENTER)]
            elif mode == 'normal':
                assert trace[1] == ('write', ROOT, 4, CENTER)
                assert e.mem_read(FIRST, len(SQUARES)) == SQUARES
                assert trace.count(('write', CENTER, 4, 0)) == 2
            elif mode == 'fault':
                assert len(faults) == 1 and faults[0][1:] == (UNMAPPED + 68, 4)
            elif mode == 'redirect':
                assert read_word(e, ALTERNATE - 68) == 0 and read_word(e, ALTERNATE - 72) == 324
            elif mode == 'readback':
                assert read_word(e, CENTER - 68) == 0x12345678
        return dict(final=dict(root=read_word(e, ROOT), faults=faults,
                               span=digest(e.mem_read(FIRST, len(SQUARES))),
                               alternate=digest(e.mem_read(ALTERNATE - 1200, 2404))), accesses=trace)

    def compare(self, variants):
        results = []
        for mode in ('normal', 'centered', 'readback', 'redirect', 'fault'):
            case = row(mode, self.observe(None, mode),
                       {role: self.observe(code, mode) for role, code in variants.items()})
            if mode == 'readback':
                assert not case['comparisons']['recomputed']['final_equal']
            results.append(case)
        return results + [self.caller(variants, GRAY)]


class SearchOracle(CubeOracle):
    def __init__(self, root):
        super().__init__(root, SEARCH, 154, '7d47e7bdb759d12d5eb89f32d896363374a86426758ec61f759336bb2309614d',
                         0x463B3B)

    def observe(self, code, mode, color, seed):
        target = {'green-fault': 0x714FFC, 'blue-fault': 0x714FF8, 'target-fault': UNMAPPED}.get(mode, TARGET)
        palette = 0x714FFF if mode == 'palette-fault' else PALETTE
        args = target, palette, UNMAPPED + 8  # The output slot must never be accessed.
        e = self.mapped(args, code)
        e.mem_map(0x710000, 0x3000)
        e.mem_map(0x714000, 4096)
        e.mem_write(STACK - 12, words(seed))
        if target != UNMAPPED:
            e.mem_write(target, words(*color))
        palette_bytes = bytes(768) if mode == 'ties' else GRAY
        e.mem_write(palette, palette_bytes[:1] if mode == 'palette-fault' else palette_bytes)
        e.mem_write(TABLE - 299 * 4, LIMITS if mode == 'no-winner' else SQUARES)
        e.mem_write(ALTERNATE - 299 * 4, LIMITS)
        e.mem_write(ROOT, words(UNMAPPED if mode == 'table-fault' else TABLE))
        if mode == 'wrap':
            e.mem_write(TABLE - 4, words(0x7FFFFFFF, 0x80000001))
        trace = []

        def access(engine, kind, address, size, value, op):
            if address != ROOT and not (0x710000 <= address < UNMAPPED or 0x714000 <= address < 0x715000):
                return
            trace.append((op, address, size, bytes(engine.mem_read(address, size)).hex() if op == 'read' else value))
            if mode == 'reload' and address == palette + 1:
                engine.mem_write(ROOT, words(ALTERNATE))

        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        results = []
        for _ in range(2 if mode == 'no-winner' else 1):
            e.reg_write(UC_X86_REG_ESP, STACK)
            faults = execute(e, CANDIDATE if code is not None else SEARCH, args)
            if faults:
                break
            results.append(e.reg_read(UC_X86_REG_EAX))
        if code is None:
            if mode.endswith('-fault'):
                assert len(faults) == 1
            elif mode == 'no-winner':
                assert results == [seed, palette + 255 * 3]
            elif mode == 'reload':
                assert results == [seed] and read_word(e, ROOT) == ALTERNATE
            elif mode == 'ties':
                assert results == [0]
            elif mode == 'wrapped-index':
                assert results == [100]
            elif mode == 'gray':
                assert results == [min(range(256), key=lambda i: sum((c - i) ** 2 for c in color))]
            assert all(event[0] == 'read' for event in trace)
        return dict(final=dict(results=results, faults=faults, root=read_word(e, ROOT)), accesses=trace)

    def compare(self, variants):
        results = []
        cases = [('gray', (100, 100, 100)), ('gray', (255, 255, 255)), ('gray', (-23, 29, 299)),
                 ('ties', (5, 14, 99)), ('wrap', (0, 0, 0)), ('reload', (3, 4, 5)),
                 ('no-winner', (3, 4, 5)), ('no-winner', (246, 234, 253)),
                 ('target-fault', ()), ('green-fault', (0,)), ('blue-fault', (0, 0)),
                 ('table-fault', (0, 0, 0)), ('palette-fault', (0, 0, 0)),
                 ('wrapped-index', (0x40000064, 100, 100))]
        for index, (mode, color) in enumerate(cases):
            args = mode, color, 0x12345678 if index % 2 else 0xDEADC0DE
            case = row(f'{mode}-{color}', self.observe(None, *args),
                       {role: self.observe(code, *args) for role, code in variants.items()})
            if mode == 'no-winner':
                assert not case['comparisons']['zeroed']['final_equal']
            if mode == 'ties':
                assert case['comparisons']['negative']['final']['results'] == [255]
            results.append(case)
        return results + [self.caller(variants, bytes(768))]
