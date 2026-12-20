"""Observe the final race-load phase from the Windows state dispatcher."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)

from table_init.contract import BASE, STACK, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

STAGE = 0x418c40
PREPARE, SPLINE, PROGRESS, SCENERY, HUD = 0x4356d0, 0x414e40, 0x418a60, 0x41cd70, 0x41e990
RESET, MODELS, GHOST, FORMAT, GRID = 0x41fe60, 0x420090, 0x420240, 0x4695c0, 0x412670
SCREEN, CALLOC, FATAL, MEDIA, INIT = 0x43dea0, 0x45afb0, 0x446560, 0x457b50, 0x457da0
PLAY, TICK, TIMING, MODE, NOTICES = 0x457ed0, 0x420c00, 0x41f8f0, 0x552f10, 0x552f24
POOL, BYTES, PATTERN, NAME, FOLDER = 0x55307c, 0x494980, 0x4989fc, 0x552f40, 0x553790
OBJECTS, PRESENT, TRACK, CONTROLS, SLOTS = 0x63c5dc, 0x50ef4c, 0x552e54, 0x5531d0, 0x63a470
TIMER = 0x552e48
PHASE = MODE + 8


class Stage(OriginalImage):
    def __init__(self, root):
        super().__init__(root, STAGE, 386, '62bda8d486aa464ff4e2fe36eaf1f21036acfe9c9fd3298d56d5aea6ed7e9320',
                         0x4172b0, 0x41738b, 2664, 'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2')
        self.targets = dict(
            _PosAnim_PrepareKeyframes=PREPARE, _Race_LoadTrackSplines=SPLINE, _Race_DrawLoadingProgress=PROGRESS,
            _Race_InitSceneryObjects=SCENERY, _Race_InitHudAssets=HUD, _Race_ResetState=RESET,
            _Race_InitTrackModelGroups=MODELS, _Race_LoadGhostData=GHOST, _sprintf=FORMAT,
            _Menu_LoadSpatialGrid=GRID, _Race_ConfigureScreenResolution=SCREEN,
            _Mem_Calloc=CALLOC, _Mem_FatalOutOfMemory=FATAL, _Audio_CheckCDMediaPresent=MEDIA,
            _Audio_InitCDTracks=INIT, _Audio_PlayCDTrack=PLAY, _Timer_GetDeltaTime=TICK,
            _Race_ResetRacerTiming=TIMING)
        self.bindings = dict(
            _g_raceControlCache=CONTROLS, _g_currentTrackBaseName=NAME, _g_currentTrackDir=FOLDER,
            _g_sceneSurfaceFormat=PATTERN, _g_lisaSpatialObjects=OBJECTS, _g_raceMemoryPool=POOL,
            _g_pRaceNotifications=NOTICES, _g_raceMemoryBytesAllocated=BYTES, _g_raceNetworkState=MODE,
            _g_lastHotkeyScancode=0x563c18, _g_raceExitFlag=0x563d88,
            _g_menuCarModelActiveSlots=SLOTS, _g_RaceTimer_P2=TIMER,
            _g_gameNetworkEventCode=0x54f97c, _g_gameQuittingPlayerIndex=0x54f9a8,
            _g_gameHostQuitFlag=0x5532ac, _g_gameHostRestartFlag=0x563ce4,
            _g_cdAudioMediaPresent=PRESENT, _g_CurrentCdTrackNumber=TRACK)
        assert self.image[PATTERN-BASE:PATTERN-BASE+16] == b'LEVELS\\%s%s.SRF\0'

    def observe(self, code, mode, present, change, track):
        e = self.mapped((), code)
        e.reg_write(UC_X86_REG_FPCW, 0x37f)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for address in self.bindings.values():
            e.mem_write(address, words(0xbabeface))
        e.mem_write(CONTROLS, b'\xaa'*176)
        e.mem_write(SLOTS, b'\xcd'*92)
        e.mem_write(TIMER, b'\x77'*8)
        e.mem_write(PHASE, words(99))
        e.mem_write(MODE, words(mode))
        e.mem_write(BYTES, words(0xffffff00))
        e.mem_write(PATTERN, b'LEVELS\\%s%s.SRF\0')
        e.mem_write(FOLDER, track.encode()+b'\\\0')
        e.mem_write(NAME, track.encode()+b'\0')
        e.mem_write(POOL, words(17))
        e.mem_write(PRESENT, words(1-present))
        e.mem_write(TRACK, words(11))
        events, calls = [], []
        path = None

        def string(address):
            return bytes(e.mem_read(address, 52)).split(b'\0', 1)[0]

        def external(uc, pc, size, data):
            nonlocal path
            count = {PROGRESS: 1, FORMAT: 4, GRID: 2, CALLOC: 2, PLAY: 1}.get(pc, 0)
            sp = uc.reg_read(UC_X86_REG_ESP)
            args = tuple(read_word(uc, sp + 4 + j*4) for j in range(count))
            result = 0xc1234567
            if pc == FORMAT:
                path, pattern, folder, name = args
                value = string(pattern) % (string(folder), string(name))
                assert sp+20 <= path <= STACK-52 and len(value) < 52
                uc.mem_write(path, value + b'\0')
                args = ('local', pattern, folder, name, value.decode())
                uc.mem_write(OBJECTS, words(0x700008))
                result = len(value)
            elif pc == GRID:
                assert args[0] == path
                args = (string(path).decode(), args[1])
                result = 0 if change == 'grid' else 1
            elif pc == SCREEN:
                uc.mem_write(POOL, words(3))
                result = 0
            elif pc == CALLOC:
                result = 0 if change in ('fail', 'return') else 0x712348
                if change == 'charge':
                    uc.mem_write(BYTES, words(99))
                    uc.mem_write(MODE, words(2))
            elif pc == FATAL and change == 'return':
                uc.mem_write(MODE, words(2))
            elif pc == MEDIA:
                uc.mem_write(PRESENT, words(present))
            elif pc == INIT:
                uc.mem_write(TRACK, words(-9))
            calls.append((pc, args))
            events.append(('call', pc, args, result))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0xaaaaaaaa)
            uc.reg_write(UC_X86_REG_EDX, 0xbbbbbbbb)

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                if address == PHASE and change == 'phase':
                    uc.mem_write(PHASE, words(2 if mode == 2 else 4))
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            events.append((op, address, size, value & ((1 << (size*8))-1)))

        for pc in self.targets.values():
            e.mem_write(pc, b'\xd9\xe8\xc3' if pc == TICK else b'\xc3')
            e.hook_add(UC_HOOK_CODE, external, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=BASE, end=0x6fffff)
        faults = execute(e, STAGE if code is None else CANDIDATE)
        top = e.reg_read(UC_X86_REG_FPSW) & 0x3800
        if code is None:
            assert not faults and not top
            assert [a[0] for pc, a in calls if pc == PROGRESS] == [75, 78, 81, 84, 90, 95, 100]
            assert calls[:2] == [(PREPARE, ()), (SPLINE, ())]
            assert (GRID, (f'LEVELS\\{track}\\{track}.SRF', 0x700008)) in calls
            assert (CALLOC, (3, 600)) in calls and not any(e.mem_read(CONTROLS, 176))
            assert read_word(e, BYTES) == (699 if change == 'charge' else 344)
            assert ((FATAL, ()) in calls) == (change in ('fail', 'return'))
            assert ((PLAY, (0xfffffff7,)) in calls) == (read_word(e, PHASE) == 4 and present == 1)
            assert calls[-2:] == [(TICK, ()), (TIMING, ())]
        return dict(final=dict(calls=calls, faults=faults, top=top, control=e.reg_read(UC_X86_REG_FPCW),
                               world=digest(e.mem_read(0x490000, 0x1b0000))), accesses=events)

    def compare(self, variants):
        tracks = ('CANADA', 'USA', 'ICELAND', 'BRAZIL', 'CARIB', 'JAPAN', 'AUSTRIA')
        cases = [(mode, media, 'normal', t) for mode in (0, 2) for media in (0, 1) for t in tracks]
        cases.extend((m, p, c, 'X'*19) for m in (-1, 2, 3) for p in (1, 2)
                     for c in ('grid', 'charge', 'fail', 'return', 'phase'))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
