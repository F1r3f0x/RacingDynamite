"""Exercise band construction and search through the retail shading builder."""
import struct

from unicorn import (UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE,
                     UC_HOOK_MEM_INVALID, UcError)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ESP, UC_X86_REG_EIP,
                               UC_X86_REG_EFLAGS)

from table_init.contract import (BASE, CANDIDATE, CENTER, POINTER, PRESERVED, STACK, STOP,
                                 VALUES, OriginalImage, digest, read_word, row, words)

CLASSIFY, SEARCH, AVERAGE, FALLBACK = 0x4024e0, 0x4026c0, 0x402690, 0x4028a0
CLASSIFY_SHA = '6f705d9d925b0ac8004552b126a9323b3f072ec5f09fc0225c0c4911019b59a5'
SEARCH_SHA = '7f61cf17ef1a46aab8ce6e9eaef5fb8b375f3a02c14c82f96ef694fa6384c5e8'
SHADE, SHADE_SHA = 0x4023b0, '4e14a47c56ec450850a6a8aa58d6f7ba3d2b995c9552d418085061a7b8a87fbb'
BANDS, GREEN, RED = 0x4bcd60, 0x4bdd60, 0x4be160
PALETTE, TARGET, OUTPUT, END = 0x710000, 0x710500, 0x710600, 0x711000
FORWARDED = 0xabcdefff


def shading_args():
    return (TARGET, 1, TARGET, 1, OUTPUT, PALETTE, FORWARDED)


def setup(e):
    e.mem_map(PALETTE, 4096)
    e.mem_write(PALETTE, bytes([160] * 3 + [212, 212, 180] + [96] * 3))
    e.mem_write(TARGET, bytes([180] * 3))
    e.mem_write(OUTPUT, b'\xee\xdd')
    e.mem_write(BANDS, b'\xa5' * 6144)


def run_image(e, start, args, sp=STACK):
    faults = []

    def fault(_, kind, address, width, value, data):
        faults.append(('memory', kind, address, width))
        return False

    def interrupt(uc, number, data):
        faults.append(('interrupt', number))
        uc.emu_stop()

    e.hook_add(UC_HOOK_MEM_INVALID, fault)
    e.hook_add(UC_HOOK_INTR, interrupt)
    try:
        e.emu_start(start, STOP, count=2000000)
    except UcError:
        if not faults:
            raise
    if not faults:
        assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == sp + 4
        assert e.mem_read(sp, 4 * (1 + len(args))) == words(STOP, *args)
        assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES
        assert e.reg_read(UC_X86_REG_EFLAGS) & 0x400 == 0
    return faults


class ClassifyOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, CLASSIFY, 424, CLASSIFY_SHA, SHADE, 0x4023bc, 155, SHADE_SHA)
        self.targets = dict(_Color_AverageRGB=AVERAGE)
        self.bindings = dict(_g_paletteBands=BANDS, _g_paletteChromaticityGreen=GREEN,
                             _g_paletteChromaticityRed=RED)
        assert self.image[BANDS - BASE:RED + 1024 - BASE] == bytes(6144)

    def observe(self, code, mode, value=0):
        caller = mode == 'shade'
        ptr = dict(red=RED, green=GREEN, bands=BANDS, spill=GREEN - 4,
                   fault=END - value).get(mode, PALETTE)
        e = self.mapped(shading_args() if caller else (ptr,), code, caller)
        setup(e)
        if not caller:
            if mode == 'fault':
                e.mem_write(ptr, bytes(value))
            elif mode == 'gray':
                e.mem_write(ptr, bytes([value]) * 768)
            elif mode == 'red':
                # The first red publication erases the only nonzero byte.
                e.mem_write(ptr, bytes([0, 1, 0]) * 256)
            else:
                e.mem_write(ptr, bytes((i * 13 + value) % 256 for i in range(768)))
        trace, calls = bytearray(), []

        def average(uc, pc, size, data):
            calls.append(read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4))

        def access(uc, kind, address, size, value, op):
            trace.extend(struct.pack('<BIBI', op, address, size, value & 0xffffffff if op else 0))

        e.hook_add(UC_HOOK_CODE, average, begin=AVERAGE, end=AVERAGE)
        for lo, hi in ((BANDS, RED + 1023), (PALETTE, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 0, begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 1, begin=lo, end=hi)
        start = SHADE if caller else CLASSIFY if code is None else CANDIDATE
        faults = run_image(e, start, shading_args() if caller else (ptr,))
        if code is None:
            assert calls == [ptr + (i % 256) * 3 for i in range(len(calls))]
            if mode == 'fault':
                assert faults and faults[0][0] == 'memory'
            else:
                assert len(calls) == 1024
                if mode == 'red':
                    assert faults == [('interrupt', 0)] and read_word(e, RED) == 0
                elif mode == 'shade':
                    assert not faults and e.mem_read(OUTPUT, 2) == bytes([1, 221])
                elif mode in ('gray', 'ramp'):
                    assert not faults
                    palette = bytes(e.mem_read(ptr, 768))
                    colors = list(struct.iter_unpack('BBB', palette))
                    for band, (lo, hi) in enumerate(((-1, 96), (32, 160), (96, 224), (160, 256))):
                        indices = [i for i, rgb in enumerate(colors) if lo < sum(rgb) // 3 < hi]
                        if len(indices) < 256:
                            indices.append(-1)
                        assert e.mem_read(BANDS + band * 1024, 4 * len(indices)) == words(*indices)
                    for channel, base in enumerate((RED, GREEN)):
                        expected = [255 * rgb[channel] // sum(rgb) if sum(rgb) else 85 for rgb in colors]
                        assert e.mem_read(base, 1024) == words(*expected)
        return dict(final=dict(faults=faults, bands=digest(e.mem_read(BANDS, 6144)),
                               arena=digest(e.mem_read(PALETTE, 4096))),
                    accesses=dict(count=len(trace) // 10, trace=digest(trace), averages=digest(words(*calls))))

    def compare(self, variants):
        cases = [('gray', i) for i in (0, 32, 33, 95, 96, 97, 159, 160, 161, 223, 224, 255)]
        cases += [(mode,) for mode in ('shade', 'red', 'green', 'bands', 'spill', 'ramp')]
        cases += [('fault', n) for n in (0, 1, 2, 3, 766, 767)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]


class SearchOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, SEARCH, 328, SEARCH_SHA, SHADE, 0x40241c, 155, SHADE_SHA)
        self.targets = dict(_Color_FindNearestColor=FALLBACK)
        self.bindings = dict(_g_paletteBands=BANDS, _g_paletteChromaticityRed=RED,
                             _g_tableOfSquares=POINTER)

    def observe(self, code, mode, value=0):
        caller = mode == 'shade'
        guarded = mode.startswith('guard')
        target = END - value if mode == 'input' else TARGET
        args = shading_args() if caller else (target, PALETTE, FORWARDED)
        e = self.mapped(args, code, caller)
        setup(e)
        sp = STACK
        if guarded:
            sp = STACK + 0x800 - 12
            args = args[:2]
            e.mem_write(sp, words(STOP, *args))
            e.reg_write(UC_X86_REG_ESP, sp)
        if not caller:
            rgb = (180, 180, 180)
            if mode == 'divide':
                rgb = (0x80000000, 0x7fffffff, 0)
            if mode == 'sum':
                gray, extra = divmod(value, 3)
                rgb = (gray, gray, gray + extra)
            e.mem_write(TARGET, words(*rgb))
            e.mem_write(POINTER, words(CENTER))
            e.mem_write(CENTER - 1200, words(*(n * n for n in range(-300, 301))))
            e.mem_write(RED, words(85, 89, 85))
            for band in range(-1, 4):
                e.mem_write(BANDS + band * 1024, words(band + 2, -1))
            e.mem_write(BANDS + 3072, words(1, -1))
            if mode in ('empty', 'guard-fallback'):
                e.mem_write(BANDS + 3072, words(-1))
            elif mode == 'redirect':
                e.mem_write(PALETTE + 3, bytes([188, 192, 196]))
            elif mode == 'window':
                e.mem_write(RED + 4, words(value))
            elif mode == 'distance':
                e.mem_write(CENTER, words(value - 2048))
            elif mode == 'tie':
                e.mem_write(PALETTE + 6, bytes([212, 212, 180]))
                e.mem_write(BANDS + 3072, words(2, 1, 2, -2, 0))
            elif mode == 'squares':
                e.mem_write(POINTER, words(END + 0x1000))
            elif mode == 'prune':
                e.mem_write(BANDS + 3072, words(1, 2, 0, -1))
                e.mem_write(PALETTE + 6, bytes([value, 240, 180]))
        trace, fallback, forwarded = bytearray(), [], []
        redirect = mode == 'redirect'
        value_channel = value

        def access(uc, kind, address, size, value, op):
            nonlocal redirect
            if redirect and not op and address == PALETTE + 3 + value_channel:
                uc.mem_write(POINTER, words(END + 0x1000))
                redirect = False
            trace.extend(struct.pack('<BIBI', op, address, size, value & 0xffffffff if op else 0))

        def slot(uc, kind, address, size, value, data):
            forwarded.append((address, size))

        def full_search(uc, pc, length, data):
            fallback.append(struct.unpack('<III', uc.mem_read(uc.reg_read(UC_X86_REG_ESP) + 4, 12)))

        for lo, hi in ((BANDS - 1024, RED + 1023), (PALETTE, END - 1),
                       (CENTER - 1200, CENTER + 1203), (POINTER, POINTER + 3)):
            e.hook_add(UC_HOOK_MEM_READ, access, 0, begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 1, begin=lo, end=hi)
        if not caller:
            e.hook_add(UC_HOOK_MEM_READ, slot, begin=sp + 12, end=sp + 15)
        e.hook_add(UC_HOOK_CODE, full_search, begin=FALLBACK, end=FALLBACK)
        start = SHADE if caller else SEARCH if code is None else CANDIDATE
        faults = run_image(e, start, args, sp)
        result = None if faults or caller else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            if mode == 'guard-fallback':
                assert faults and faults[0][2] == sp + 12 and not fallback
            elif mode == 'redirect':
                # At red the original has already loaded the square pointer.
                delta = -12 if value < 2 else -16
                assert not redirect and faults and faults[0][2] == END + 0x1000 + delta * 4
            elif mode in ('input', 'squares'):
                assert faults and faults[0][0] == 'memory'
            elif mode == 'divide':
                assert faults == [('interrupt', 0)]
            else:
                assert not faults
                if caller:
                    assert e.mem_read(OUTPUT, 2) == bytes([1, 221])
                else:
                    assert forwarded == ([(sp + 12, 4)] if fallback else [])
                    assert not fallback or fallback == [args]
                    if mode == 'window':
                        assert result == int(65 < value < 105)
                    if mode == 'distance':
                        assert bool(fallback) == (value > 2048)
                    if mode == 'tie':
                        assert result == 2
                    if mode == 'guard-fast':
                        assert result == 1
        return dict(final=dict(faults=faults, result=result, fallback=fallback,
                               bands=digest(e.mem_read(BANDS - 1024, 7168)),
                               arena=digest(e.mem_read(PALETTE, 4096))),
                    accesses=dict(count=len(trace) // 10, trace=digest(trace), forwarded=forwarded))

    def compare(self, variants):
        cases = [(mode,) for mode in ('shade', 'divide', 'squares', 'guard-fast', 'guard-fallback', 'tie', 'empty')]
        cases += [('redirect', n) for n in range(3)]
        cases += [('input', n) for n in (0, 4, 8, 11)]
        cases += [('sum', n) for n in (-3, -1, 0, 1, 85, 86, 87, 170, 171, 172, 255, 256, 257, 342, 765)]
        cases += [('window', n) for n in (0, 64, 65, 66, 104, 105, 106)]
        cases += [('distance', n) for n in (-1, 2047, 2048, 2049)]
        cases += [('prune', n) for n in (100, 180, 212, 255)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
