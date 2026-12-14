"""Compare the screen copy and optional surface presentation after loading."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from race_shade.contract import BACK, BACKGROUND, COPY, END, FRAME, PAGE, PROGRESS, PROGRESS_SHA, SHADES, SOURCE, SRC, TABLE
from table_init.contract import CANDIDATE, OriginalImage, digest, execute, read_word, row, words

PRESENT, COPY_PIXELS, SHOW = 0x446410, 0x456b70, 0x456c90
MODE, WIDTH, HEIGHT, PRIMARY, TYPE1 = 0x4949c4, 0x553000, 0x563c10, 0x50e778, 0x50e688
DISPLAY, ALTERNATE = COPY + 4, COPY + 8
COPY_SLOT, DISPLAY_SLOT = 0x50eb80, 0x50eb88


class PresentOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, PRESENT, 99, 'c082c75f6884e0f48cead6dba69d532eeaacaf618ea53c56b891015742f529d5',
                         PROGRESS, 0x418b55, 257, PROGRESS_SHA)
        self.targets = dict(_Gfx_SurfaceCopyPixelsDispatch=COPY_PIXELS, _Gfx_PresentSurfaceNative=SHOW)
        self.bindings = dict(_g_raceViewportMode4949C4=MODE, _g_gameWidth553000=WIDTH,
                             _g_gameHeight563C10=HEIGHT, _g_gameSurfaceBuffer563DB0=FRAME,
                             _g_nativePrimarySurface=PRIMARY, _g_nativeType1Surfaces=TYPE1)
        assert self.image[MODE - 0x400000:MODE - 0x400000 + 4] == words(0)

    def observe(self, code, mode, view, width=320, height=200):
        caller = mode == 'loading'
        args = (50,) if caller else ()
        e = self.mapped(args, code, caller)
        e.mem_map(COPY, 4096)
        for address, value in ((MODE, view), (WIDTH, width), (HEIGHT, height),
                               (COPY_SLOT, COPY), (DISPLAY_SLOT, DISPLAY)):
            e.mem_write(address, words(value))
        e.mem_write(FRAME, b'\x53' * 64000)
        if caller:
            e.mem_map(PAGE, END - PAGE)
            e.mem_write(SRC, SOURCE)
            e.mem_write(BACK, BACKGROUND)
            e.mem_write(SHADES, TABLE)
            for addr, value in ((0x525e94, BACK), (0x563d40, SRC), (0x5dfe64, SHADES),
                                (0x552fd4, 0), (0x639933, 0), (0x63f2e0, 1), (0x63f2e8, 1)):
                e.mem_write(addr, words(value))
        trace, calls = [], []
        if mode == 'bad-copy':
            e.mem_write(COPY_SLOT, words(0))
        if mode == 'bad-show':
            e.mem_write(DISPLAY_SLOT, words(0))

        def callback(uc, address, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            if address == COPY:
                params = struct.unpack('<9I', uc.mem_read(sp + 4, 36))
                event = ('copy', *params, digest(uc.mem_read(FRAME, 64000)))
                uc.mem_write(params[6] + 4, words(123))
                if mode == 'change':
                    uc.mem_write(MODE, words(int(view != 1)))
                    uc.mem_write(DISPLAY_SLOT, words(ALTERNATE))
                    uc.mem_write(WIDTH, words(640))
                    uc.mem_write(HEIGHT, words(480))
            else:
                dest = read_word(uc, sp + 4)
                event = ('show', address, dest, read_word(uc, dest + 4))
            calls.append(event)
            trace.append(event)
            uc.reg_write(UC_X86_REG_EAX, 0xffffffff if mode == 'failure' else 1)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

        def access(uc, kind, address, size, value, op):
            if address in (MODE, HEIGHT, WIDTH, COPY_SLOT, DISPLAY_SLOT):
                if op == 'read':
                    value = read_word(uc, address)
                    if address == HEIGHT and mode == 'width-change':
                        uc.mem_write(WIDTH, words(512))
                trace.append((op, address, size, value & 0xffffffff))

        for address in (COPY, DISPLAY, ALTERNATE):
            e.hook_add(UC_HOOK_CODE, callback, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        entry = PROGRESS if caller else CANDIDATE if code is not None else PRESENT
        faults = execute(e, entry, args)
        if code is None:
            fault = mode == 'bad-copy' or (mode == 'bad-show' and view != 1)
            assert bool(faults) == fault
            if not caller:
                assert [item[1] for item in trace[:3]] == [MODE, HEIGHT, WIDTH]
            if mode != 'bad-copy':
                w = 512 if mode == 'width-change' else width & 0xffffffff
                dest = PRIMARY if view == 1 else TYPE1
                assert calls[0][:-1] == ('copy', FRAME, w, 0, 0, w, height & 0xffffffff, dest, 0, 0)
                if view != 1 and not fault:
                    assert calls[1:] == [('show', ALTERNATE if mode == 'change' else DISPLAY, TYPE1, 123)]
                else:
                    assert len(calls) == 1
        return dict(final=dict(faults=faults, calls=calls, records=digest(e.mem_read(TYPE1, 288)),
                               settings=[read_word(e, addr) for addr in (MODE, WIDTH, HEIGHT, DISPLAY_SLOT)]),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode, view) for mode in ('normal', 'failure', 'change', 'width-change', 'bad-copy', 'bad-show')
                 for view in (0, 1, 2, -1)]
        cases += [('loading', view) for view in (0, 1)]
        cases += [('size', view, w, h) for view in (0, 1) for w, h in ((0, 0), (-7, 11), (800, 600))]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
