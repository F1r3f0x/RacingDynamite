"""Inspect scaling, player rectangles, two rasterizer calls and scene reset."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EIP, UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

ENTRY, VIEWPORT, BRIDGE, RESET, LOG, EXIT = 0x43e2a0, 0x4471e0, 0x43e6a0, 0x43e6d0, 0x45b5c0, 0x4697e0
WIDTH, HEIGHT, SIZE, SPLIT, MODE, COUNT = 0x553000, 0x563c10, 0x527f28, 0x55306c, 0x552f58, 0x6192f0
PLAYERS, CONFIGS, CONTEXT, BUFFER = 0x552ffc, 0x5daff4, 0x498730, 0x563db0
TABLE, FACTORS, COMMANDS, LOOKUP = 0x4949f0, 0x47a848, 0x63c5bc, 0x563be4
VIEW_W, VIEW_H, PROJ_W, PROJ_H, SCALE_X, SCALE_Y = 0x5285c4, 0x552f50, 0x552d80, 0x552f5c, 0x498478, 0x49847c
PLAYER, CONFIG, END = 0x710000, 0x711000, 0x712000
ERROR = '??_C@_0CB@HLJF@Error?5while?5initializing?5lisaGM?6@'


class SceneOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 1015, '1237104055161942109a122f87c7b33d0251e09753c63dedf30729b2ac664b6f',
                         0x43dea0, 0x43e287, 1021, 'f25471b9ac8afed02e38c8a081182f3b0f3aa2b3e5f55672fa25ff17e2ebbc48')
        self.targets = dict(__ftol=FTOL, _Lisa_SetCameraViewport=VIEWPORT, _Lisa_InitRasterizerBridge=BRIDGE,
                            _Race_SceneReset=RESET, _Log_Printf=LOG, _exit=EXIT)
        self.runtime = locked_conversion(root, self.image)
        self.bindings = dict(_g_IsSplitScreen=SPLIT, _g_SplitScreenMode=MODE, _g_gameWidth553000=WIDTH,
                             _g_ScreenSizeSetting=SIZE, _g_viewportScreenScaleTable=TABLE,
                             _g_raceSceneFactors=FACTORS, _g_gameHeight563C10=HEIGHT, _g_CameraViewportWidth=VIEW_W,
                             _g_CameraViewportHeight=VIEW_H, _g_raceProjectionWidth552D80=PROJ_W,
                             _g_raceProjectionHeight552F5C=PROJ_H, _g_NumRacers=COUNT, _g_pGamePlayers=PLAYERS,
                             _g_pVehicleConfigs=CONFIGS, _g_menuRasterContext=CONTEXT, _g_lisaDrawCommands=COMMANDS,
                             _g_pActiveTAB=LOOKUP, _g_gameSurfaceBuffer563DB0=BUFFER,
                             _g_raceProjectionScaleX498478=SCALE_X, _g_raceProjectionScaleY49847C=SCALE_Y)
        self.bindings[ERROR] = 0x4995c8
        for a, value in ((0x4995c8, b'Error while initializing lisaGM\n\0'), (SCALE_X, words(6553500, 6553500)),
                         (TABLE, struct.pack('<8d', 1, 1, .8, 1, .6, 1, .5, .83)),
                         (FACTORS, struct.pack('<3d', .5, 204.796875, 327.675))):
            assert self.image[a-BASE:a-BASE+len(value)] == value

    def observe(self, code, test, split=1, mode=0, count=2, size=0, width=320, height=200, control=0x037f):
        e = self.mapped((), code)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.mem_map(PLAYER, END - PLAYER)
        e.mem_write(PLAYER, bytes(range(256)) * 32)
        for a, v in ((SPLIT, split), (MODE, mode), (COUNT, count), (SIZE, size), (WIDTH, width), (HEIGHT, height),
                     (PLAYERS, END - 48 if test == 'bad-player' else PLAYER),
                     (CONFIGS, END - 96 if test == 'bad-config' else CONFIG),
                     (LOOKUP, 0x700000), (COMMANDS, 0x701000)):
            e.mem_write(a, words(v))
        trace, calls = [], []

        def access(uc, kind, address, length, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, length), 'little')
            trace.append((op, address, length, value & ((1 << (8*length))-1)))
            if test == 'redirect' and op == 'w':
                if address == PLAYER + 44:
                    uc.mem_write(PLAYERS, words(PLAYER + 1024))
                if address == CONFIG + 88:
                    uc.mem_write(CONFIGS, words(CONFIG + 1024))
                if address == CONFIG + 1024 + 92:
                    uc.mem_write(CONFIGS, words(CONFIG + 2048))
                if address == CONFIG + 2048 + 100:
                    uc.mem_write(CONFIGS, words(0))
                    uc.mem_write(COUNT, words(1))
            if test == 'switch' and op == 'w' and address == VIEW_W:
                uc.mem_write(SPLIT, words(0))
                uc.mem_write(SIZE, words(3))
                uc.mem_write(HEIGHT, words(480))

        def child(uc, pc, length, data):
            argc = {VIEWPORT: 2, BRIDGE: 3, LOG: 1, EXIT: 1}.get(pc, 0)
            args = [read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4 + 4*i) for i in range(argc)]
            calls.append(pc)
            trace.append(('call', pc, *args))
            if pc == FTOL:
                return
            if pc == VIEWPORT and test == 'resize':
                uc.mem_write(WIDTH, words(123))
                uc.mem_write(HEIGHT, words(456))
            if pc == RESET and test == 'resize':
                uc.mem_write(WIDTH, words(700))
                uc.mem_write(HEIGHT, words(400))
                uc.mem_write(PROJ_H, words(-1))
            if pc == BRIDGE:
                uc.mem_write(COMMANDS, words(0x702000))
                uc.mem_write(LOOKUP, words(0x703000))
            result = 0xffffffff if pc == BRIDGE and test == 'fail'+str(calls.count(BRIDGE)) else 1
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x11223344)
            uc.reg_write(UC_X86_REG_EDX, 0x55667788)

        for a in self.targets.values():
            if a != FTOL:
                e.mem_write(a, b'\xc3')
            e.hook_add(UC_HOOK_CODE, child, begin=a, end=a)
        e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=BASE, end=END-1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=BASE, end=END-1)
        entry = ENTRY if code is None else CANDIDATE
        if test.startswith('fail'):
            e.emu_start(entry, EXIT, count=10000)
            assert e.reg_read(UC_X86_REG_EIP) == EXIT
            assert read_word(e, e.reg_read(UC_X86_REG_ESP)+4) == 1 and calls[-1] == LOG
            faults = [('exit', 1)]
        else:
            faults = execute(e, entry)
        state = (e.reg_read(UC_X86_REG_FPCW), e.reg_read(UC_X86_REG_FPSW) >> 11 & 7,
                 e.reg_read(UC_X86_REG_FPTAG))
        if code is None:
            if test.startswith('bad-'):
                assert len(faults) == 1
            elif not test.startswith('fail'):
                assert not faults and calls == [FTOL]*4 + [VIEWPORT, BRIDGE, RESET, BRIDGE]
                assert state == (control, 0, 0xffff)
                if test == 'normal' and size == 2:
                    assert read_word(e, VIEW_W) == (95 if split and mode != 1 else 191)
                if test == 'normal' and not size:
                    if split and mode != 1:
                        assert e.mem_read(PLAYER+44, 16) == words(161, 0, 320, 200)
                        assert e.mem_read(PLAYER+76+44, 16) == words(0, 0, 159, 200)
                    else:
                        assert e.mem_read(PLAYER+44, 16) == words(0, 0, 320, 200)
        return dict(final=dict(faults=faults, state=state, memory=digest(e.mem_read(PLAYER, END - PLAYER)),
                               registers=[read_word(e, a) for a in self.bindings.values()],
                               context=e.mem_read(CONTEXT, 32).hex()), accesses=trace)

    def compare(self, variants):
        cases = [(t,) for t in ('switch', 'redirect', 'resize', 'bad-player', 'bad-config', 'fail1', 'fail2')]
        for split, mode in ((0, 0), (1, 0), (1, 1), (-1, -2)):
            cases += [('normal', split, mode, 6, size) for size in range(4)]
            cases += [('bound', split, mode, count) for count in (-1, 0, 1, 8)]
        for width, height in ((0, 0), (639, 479), (800, 600), (-91, -71), (0x7fffffff, -0x80000000)):
            for control in (0x007f, 0x027f, 0x037f, 0x077f, 0x0b7f, 0x0f7f):
                cases.append(('dimensions', 1, 0, 3, 3, width, height, control))
        for control in (0x007f, 0x027f, 0x037f, 0x077f, 0x0b7f, 0x0f7f):
            for size in (1, 2):
                cases.append(('scale', 1, 0, 2, size, 640, 480, control))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
