"""Track palette publication and masked RGB fading during resolution changes."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG, UC_X86_REG_FP7)

from font_scan.contract import FTOL, locked_conversion
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

CONFIGURE = 0x43dea0
CONFIGURE_SHA = 'f25471b9ac8afed02e38c8a081182f3b0f3aa2b3e5f55672fa25ff17e2ebbc48'
RESTORE, UPLOAD = 0x441360, 0x456c40
TRACK, TABLE, COMMANDS, CONTEXT = 0x54f900, 0x563be4, 0x63c5bc, 0x498730
FADE, OUTPUT, SOURCE, MASK, END = 0x445f20, 0x4cd8a8, 0x710000, 0x711000, 0x712000


class RestoreOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, RESTORE, 42, '1991efe112ae28293696d0aa8a929151ddb36bad496622f5b70accf484070a67',
                         CONFIGURE, 0x43df65, 1021, CONFIGURE_SHA)
        self.targets = {'_Gfx_SetPaletteNative': UPLOAD}
        self.bindings = dict(_g_pTrackCOL=TRACK, _g_pActiveTAB=TABLE, _g_lisaDrawCommands=COMMANDS,
                             _g_menuRasterContext=CONTEXT)
        self.runtime = {}
        for a in (TRACK, TABLE, COMMANDS):
            assert self.image[a - BASE:a - BASE + 4] == words(0)
        assert self.image[CONTEXT - BASE:CONTEXT - BASE + 32] == words(0, 0, 0, 0, 0, 0, 319, 199)

    def observe(self, code, track, result, mode):
        e = self.mapped((), code)
        e.mem_write(TRACK, words(track))
        e.mem_write(CONTEXT, words(*range(71, 79)))
        e.mem_write(TABLE, words(0xaabbccdd))
        e.mem_write(COMMANDS, words(0x23456789))
        trace = []

        def upload(uc, pc, size, data):
            trace.append(('call', read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)))
            if mode != 'stable':
                uc.mem_write(TABLE, words(0))
                uc.mem_write(COMMANDS, words(0xffee1234))
                uc.mem_write(TRACK, words(0x9000))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 19)
            uc.reg_write(UC_X86_REG_EDX, 79)

        def access(uc, kind, address, size, value, op):
            assert size == 4
            trace.append((op, address, read_word(uc, address) if op == 'r' else value & 0xffffffff))
            if mode == 'on-store' and op == 'w' and address == CONTEXT + 12:
                uc.mem_write(COMMANDS, words(0xfacecafe))

        e.mem_write(UPLOAD, b'\xc3')
        e.hook_add(UC_HOOK_CODE, upload, begin=UPLOAD, end=UPLOAD)
        e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=BASE, end=BASE+self.size-1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=BASE, end=BASE+self.size-1)
        assert not execute(e, RESTORE if code is None else CANDIDATE)
        eax = e.reg_read(UC_X86_REG_EAX)
        if code is None:
            table, commands = (0xaabbccdd, 0x23456789) if mode == 'stable' else (0, 0xffee1234)
            assert trace == [('r', TRACK, track), ('call', (track + 8) & 0xffffffff),
                             ('r', TABLE, table), ('r', COMMANDS, commands),
                             ('w', CONTEXT + 12, table), ('w', CONTEXT, commands)]
            assert eax == result
        return dict(final=dict(eax=eax, context=e.mem_read(CONTEXT, 32).hex(),
                               pointers=[read_word(e, a) for a in (TRACK, TABLE, COMMANDS)]), accesses=trace)

    def compare(self, variants):
        cases = [(track, result, mode) for track in (0, SOURCE, 0xfffffff8, 0xffffffff)
                 for result in (0, 1, 0x80000000, 0xffffffff) for mode in ('stable', 'callback', 'on-store')]
        return [row(f'{mode}-{track:x}-{result:x}', self.observe(None, track, result, mode),
                    {k: self.observe(v, track, result, mode) for k, v in variants.items()})
                for track, result, mode in cases]


class FadeOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, FADE, 278, 'af685b05cee846605931f41a5e83136dcd96a6742f4d499e897aa1e54bc8a085',
                         CONFIGURE, 0x43dfca, 1021, CONFIGURE_SHA)
        self.targets = {'__ftol': FTOL}
        self.runtime = locked_conversion(root, self.image)
        self.bindings = {'_g_raceFadedPalette4CD8A8': OUTPUT}
        assert self.image[OUTPUT - BASE:OUTPUT - BASE + 768] == bytes(768)

    def observe(self, code, mode, factor, control=0x037f, target=(34, 34, 49)):
        src = {'self': OUTPUT, 'before': OUTPUT - 1, 'after': OUTPUT + 3,
               'short': END - 767, 'null': 0, 'unaligned': SOURCE + 1}.get(mode, SOURCE)
        mask = {'all': MASK, 'mixed': MASK, 'live': MASK, 'alias': OUTPUT,
                'offset': MASK + 1, 'tail': END - 68, 'shared': SOURCE}.get(mode, 0)
        args = (src, *target, *struct.unpack('<II', struct.pack('<d', factor)), mask)
        e = self.mapped(args, code)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        depth = int(mode[-1]) if mode.startswith('stack-') else 0
        for i in range(depth):
            e.reg_write(UC_X86_REG_FP7 - i, (0xc000000000000000, 0x3fff + i))
        top = (8 - depth) % 8
        tags = 0xffff >> (2 * depth)
        e.reg_write(UC_X86_REG_FPTAG, tags)
        e.reg_write(UC_X86_REG_FPSW, top << 11)
        e.mem_map(SOURCE, END - SOURCE)
        e.mem_write(OUTPUT - 16, b'\xcc' * 1056)
        pattern = bytes((i * 137 + 23) & 255 for i in range(768))
        if src:
            e.mem_write(src, pattern[:END - src])
        skipped = [0x80000000 if i % 3 == 1 else int(i % 3 == 2) for i in range(256)]
        if mode == 'all':
            skipped = [-1] * 256
        if mode == 'alias':
            e.mem_write(SOURCE, words(*skipped[:192]))
        if mask >= MASK:
            e.mem_write(mask, words(*skipped)[:END - mask])
        trace = bytearray()
        writes = conversions = 0

        def access(uc, kind, address, size, value, op):
            nonlocal writes
            if op == 1:
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            else:
                writes += 1
            trace.extend(struct.pack('<BBII', op, size, address, value & 0xffffffff))
            if mode == 'live' and writes == 769 and op == 2:
                uc.mem_write(MASK + 4, words(0))

        def convert(uc, pc, size, data):
            nonlocal conversions
            conversions += 1
            trace.append(3)

        e.hook_add(UC_HOOK_CODE, convert, begin=FTOL, end=FTOL)
        e.hook_add(UC_HOOK_MEM_READ, access, 1, begin=BASE, end=END-1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 2, begin=BASE, end=END-1)
        faults = execute(e, FADE if code is None else CANDIDATE, args)
        eax = None if faults else e.reg_read(UC_X86_REG_EAX)
        state = None if faults else (e.reg_read(UC_X86_REG_FPCW), e.reg_read(UC_X86_REG_FPSW) >> 11 & 7,
                                     e.reg_read(UC_X86_REG_FPTAG))
        registers = [e.reg_read(UC_X86_REG_FP7 - i) for i in range(depth)]
        if depth <= 6:
            assert registers == [(0xc000000000000000, 0x3fff + i) for i in range(depth)]
        if code is None:
            if mode in ('short', 'tail', 'null'):
                assert len(faults) == 1 and faults[0][1] == (0 if mode == 'null' else END)
                if mode != 'tail':
                    assert not conversions and writes == (767 if mode == 'short' else 0)
            else:
                assert not faults and eax == OUTPUT and writes == 768 + conversions
                if depth <= 6:
                    assert state == (control, top, tags)
                else:
                    # With seven slots occupied the emulator loses the high live slot.
                    assert state == (control, 1, 0xc003)
                    assert registers[0] != (0xc000000000000000, 0x3fff)
                if not mask:
                    assert conversions == 768
                if mode in ('all', 'mixed', 'live', 'plain', 'before') and factor == .5:
                    if mode == 'live':
                        skipped[1] = 0
                    source = pattern[:1] * 768 if mode == 'before' else pattern
                    expected = bytes(v if mask and skipped[i // 3] else v + int((target[i % 3] - v) * .5)
                                     for i, v in enumerate(source))
                    assert e.mem_read(OUTPUT, 768) == expected
        return dict(final=dict(eax=eax, faults=faults, state=state, registers=registers,
                               buffer=digest(e.mem_read(OUTPUT-16, 1056)),
                               heap=digest(e.mem_read(SOURCE, END-SOURCE))),
                    accesses=dict(writes=writes, conversions=conversions, sequence=digest(trace)))

    def compare(self, variants):
        cases = [(mode, .5) for mode in ('self', 'before', 'after', 'short', 'null', 'unaligned', 'all', 'mixed',
                                        'live', 'alias', 'offset', 'tail', 'shared', 'stack-1', 'stack-6', 'stack-7', 'plain')]
        for factor in (0, .4, .8):
            cases.append(('lightning', factor, 0x037f, (255, 255, 255)))
        for factor in (0, 1, -.25, 1.75, .1, .49999999999999994, 2**40, 2**63, float('inf'), float('nan')):
            cases.append(('plain', factor))
            cases.append(('mixed', factor))
        for control in (0x037f, 0x027f, 0x007f, 0x077f, 0x0b7f, 0x0f7f):
            for factor in (.1, -1.2, 1.0000000000000002):
                cases.append(('extremes', factor, control, (0x7fffffff, -0x80000000, -471)))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]


MODE, SURFACE, ERROR, MESSAGE, FAILED = 0x552fc0, 0x4ba6e0, 0x4989dc, 0x6035f0, 0x54f970
WIDTH, HEIGHT, BUFFER, COUNT, CONFIG = 0x553000, 0x563c10, 0x563db0, 0x6192f0, 0x5daff4
ACTIVE, SPLIT, VIEWS, WEATHER, RAIN, FACTORS = 0x552f30, 0x55306c, 0x54f98c, 0x553774, 0x563c34, 0x47a830
REBUILD, PRINT, DISPATCH, SCENE, TIMER = 0x456be0, 0x4695c0, 0x456cc0, 0x43e2a0, 0x420c00
TEXT = b'Cannot use this graphics mode.\n\0'
SURFACES = ((320, 200), (640, 480), (800, 600))


class ResolutionOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, CONFIGURE, 1021, CONFIGURE_SHA, 0x420eb0, 0x420fc7, 3342,
                         'ac1ffd9a0ffb98fcfd32bfb52c9e80b6b15376e1088d76a6865f0f1e012ebeb2')
        self.targets = dict(_Gfx_Rebuild=REBUILD, _sprintf=PRINT, _Race_RestorePalette=RESTORE,
                            _Race_FadePalette=FADE, _Gfx_SetPaletteNative=UPLOAD,
                            _Gfx_ConfigureDispatch=DISPATCH, _Race_InitGraphicsScene=SCENE,
                            _Timer_GetDeltaTime=TIMER)
        self.bindings = dict(_g_gameResolutionMode=MODE, _g_nativeSurfaceWidth=SURFACE,
                             _g_nativeSurfaceHeight=SURFACE+4, _g_nativeSurfaceBitDepth=SURFACE+8,
                             _g_nativeBackbufferCount=SURFACE+12, _g_gameHeight563C10=HEIGHT,
                             _g_gameWidth553000=WIDTH, _g_NumRacers=COUNT, _g_pVehicleConfigs=CONFIG,
                             _g_WeatherActive=ACTIVE, _g_IsSplitScreen=SPLIT, _g_WeatherViewportCount=VIEWS,
                             _g_WeatherType=WEATHER, _g_pRainMesh_P2=RAIN, _g_pTrackCOL=TRACK,
                             _g_gameSurfaceBuffer563DB0=BUFFER, _g_graphicsModeErrorText=ERROR,
                             _g_gameErrorMessage=MESSAGE, _g_gameGraphicsInitErrorFlag=FAILED,
                             _g_raceResolutionRainFactors=FACTORS)
        self.runtime = {}
        for a, value in ((SURFACE, words(640, 480, 8, 1)), (FACTORS, struct.pack('<dd', .02, .5)),
                         (ERROR, TEXT), (BUFFER, bytes(480000)), (MESSAGE, bytes(256))):
            assert self.image[a-BASE:a-BASE+len(value)] == value
        for a in (MODE, WIDTH, HEIGHT, COUNT, CONFIG, ACTIVE, SPLIT, VIEWS, WEATHER, RAIN, TRACK, FAILED):
            assert self.image[a-BASE:a-BASE+4] == words(0)

    def observe(self, code, mode, test, count=2, rain=99, dims=(5, 3), control=0x037f):
        e = self.mapped((), code)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.mem_map(SOURCE, END - SOURCE)
        e.mem_write(SOURCE, b'\x77' * (END - SOURCE))
        e.mem_write(BUFFER - 4, b'\xab' * 480008)
        e.mem_write(MASK, words(12, rain))
        configs = END - 100 if test == 'short' else SOURCE
        for addr, val in ((MODE, mode), (CONFIG, configs), (COUNT, count), (WIDTH, 13), (HEIGHT, 9),
                          (ACTIVE, 2 if test == 'inactive' else 1), (SPLIT, int(test == 'split')),
                          (VIEWS, 0 if test == 'views' else 1), (WEATHER, -1 if test == 'snow' else 1),
                          (RAIN, 0 if test == 'bad-rain' else MASK), (TRACK, MASK + 40), (FAILED, 7)):
            e.mem_write(addr, words(val))
        trace, calls = [], []
        cleared = 0

        def access(uc, kind, address, size, value, op):
            nonlocal cleared
            if BUFFER <= address < BUFFER + 480000:
                assert op == 'w' and value == 0 and address == BUFFER + cleared
                assert size in (1, 4) and calls[-1] == DISPATCH
                if size == 4:
                    assert cleared % 4 == 0
                else:
                    trace.append((op, address, size, value))
                cleared += size
                return
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & ((1 << (size * 8)) - 1)))
            if test == 'redirect' and op == 'w':
                if address == SOURCE + 88:
                    uc.mem_write(CONFIG, words(SOURCE + 1024))
                if address == SOURCE + 1024 + 92:
                    uc.mem_write(CONFIG, words(SOURCE + 2048))
                if address == SOURCE + 2048 + 96:
                    uc.mem_write(CONFIG, words(SOURCE))
                    uc.mem_write(COUNT, words(1))

        def child(uc, pc, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            argc = {FADE: 7, UPLOAD: 1, DISPATCH: 5, PRINT: 2}.get(pc, 0)
            args = [read_word(uc, sp + 4 + 4 * i) for i in range(argc)]
            calls.append(pc)
            trace.append(('call', pc, *args))
            result = 0xffffffff
            if pc == REBUILD:
                if test == 'fail' or (test == 'chain-fail' and calls.count(pc) == 2):
                    result = 0
                if test == 'grow':
                    uc.mem_write(COUNT, words(4))
            if pc == PRINT:
                assert args == [MESSAGE, ERROR]
                uc.mem_write(MESSAGE, TEXT)
            if pc == RESTORE:
                uc.mem_write(TRACK, words(0xfffffff8))
                if test == 'disable':
                    uc.mem_write(WEATHER, words(0))
            if pc == FADE:
                result = OUTPUT
            if pc == UPLOAD and test in ('chain', 'chain-fail'):
                uc.mem_write(MODE, words(calls.count(UPLOAD)))
            if pc == DISPATCH and dims is not None:
                uc.mem_write(WIDTH, words(dims[0]))
                uc.mem_write(HEIGHT, words(dims[1]))
            if pc == SCENE:
                trace.append(('cleared', cleared))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x23232323)
            uc.reg_write(UC_X86_REG_EDX, 0x56565656)

        for addr in self.targets.values():
            e.mem_write(addr, b'\xd9\xe8\xc3' if addr == TIMER else b'\xc3')
            e.hook_add(UC_HOOK_CODE, child, begin=addr, end=addr)
        e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=BASE, end=END-1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=BASE, end=END-1)
        faults = execute(e, CONFIGURE if code is None else CANDIDATE)
        eax = None if faults else e.reg_read(UC_X86_REG_EAX)
        state = (e.reg_read(UC_X86_REG_FPCW), e.reg_read(UC_X86_REG_FPSW) >> 11 & 7,
                 e.reg_read(UC_X86_REG_FPTAG))
        if code is None:
            if test in ('bad-rain', 'short'):
                assert len(faults) == 1 and faults[0][1] == (4 if test == 'bad-rain' else END)
            else:
                assert not faults and eax == 0 and state == (control, 0, 0xffff)
                if test in ('fail', 'chain-fail'):
                    assert calls[-2:] == [REBUILD, PRINT] and read_word(e, FAILED) == 1
                    assert e.mem_read(MESSAGE, 32) == TEXT
                else:
                    assert calls[-3:] == [DISPATCH, SCENE, TIMER] and read_word(e, FAILED) == 7
                    w, h = dims or SURFACES[mode]
                    product = (w * h) & 0xffffffff
                    assert cleared == (product if product < 0x80000000 else 0)
                    if test == 'chain':
                        assert calls == [REBUILD, RESTORE, FADE, UPLOAD] * 3 + [DISPATCH, SCENE, TIMER]
                    if test == 'full':
                        assert e.mem_read(SOURCE + 88, 16) == (
                            words(200, 164) + struct.pack('<d', 25) if mode == 0 else
                            words(*([425 if mode == 1 else 550] * 2)) + struct.pack('<d', 10))
                    if test in ('split', 'inactive', 'views', 'snow', 'disable'):
                        assert FADE not in calls
        return dict(final=dict(eax=eax, faults=faults, state=state, cleared=cleared,
                               memory=digest(e.mem_read(SOURCE, END - SOURCE)),
                               surface=digest(e.mem_read(BUFFER - 4, 480008)),
                               error=digest(e.mem_read(MESSAGE, 256)),
                               globals=[read_word(e, a) for a in self.bindings.values()]), accesses=trace)

    def compare(self, variants):
        cases = [(0, 'chain'), (0, 'chain-fail'), (-1, 'unknown'), (3, 'unknown')]
        for mode in range(3):
            cases.append((mode, 'full', 6, 100, None))
            for test in ('fail', 'bad-rain', 'short', 'split', 'inactive', 'views', 'snow',
                         'disable', 'redirect', 'grow'):
                cases.append((mode, test))
            for count in (-1, 0, 1, 8):
                cases.append((mode, 'count', count))
            for dims in ((0, 1), (-3, 5), (65536, 65536), (65535, 65537), (1, 1), (2, 3)):
                cases.append((mode, 'resize', 2, -99, dims))
        for control in (0x037f, 0x027f, 0x007f, 0x077f, 0x0b7f, 0x0f7f):
            for rain in (0, -1, -37, 0x7fffffff, -0x80000000):
                cases.append((1, 'rain', 1, rain, (4, 3), control))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
