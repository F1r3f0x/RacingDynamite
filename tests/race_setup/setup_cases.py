"""Observe the stage-three scenery, weather and racer timing boundaries."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)

from font_scan.contract import FTOL, locked_conversion
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

SCENERY, WEATHER, TIMING, SKIDS = 0x41cd70, 0x41cea0, 0x41f8f0, 0x41ce20
PARENT = '62bda8d486aa464ff4e2fe36eaf1f21036acfe9c9fd3298d56d5aea6ed7e9320'
SCENE = 'a29491bed5b486d79fc659b3c2a83b3b6061237f2166a57ce75ce08123388f9b'
POOL, BYTES, CALLOC, FATAL = 0x55307c, 0x494980, 0x45afb0, 0x446560
LOG, EXIT, CREATE, MOVE, SOUND = 0x45b5c0, 0x4697e0, 0x446d90, 0x446eb0, 0x43e710
TRACK, COUNT, RACERS, SAVED, BEST, FRAME, PAUSE = 0x552fc4, 0x6192f0, 0x5daffc, 0x6393a0, 0x54f9b0, 0x49373c, 0x525e48
GEOMETRY, PARTICLES, SLOTS, MESSAGE = 0x528800, 0x5db040, 0x54f994, 0x498f38
TYPE, VIEWS, FIRST, SECOND, OBJECTS, TEXT = 0x553774, 0x54f98c, 0x563c34, 0x563c30, 0x553030, 0x498f78
TICK, ACTIVE, VOICES, FLAGS, PAIR_A, PAIR_B = 0x563cf4, 0x552f30, 0x525e50, 0x525e30, 0x563d28, 0x563d38
BUFFER, MESH_A, MESH_B, ARRAY, END = 0x700000, 0x710000, 0x71a000, 0x724000, 0x730000


class Setup(OriginalImage):
    def __init__(self, root, entry):
        self.entry = entry
        self.runtime = {}
        self.targets = dict(_Mem_Calloc=CALLOC, _Mem_FatalOutOfMemory=FATAL, _Lisa_CreateDynamicObject=CREATE,
                            _Log_Printf=LOG, _exit=EXIT)
        self.bindings = dict(_g_variable55307C=POOL, _g_variable494980=BYTES)
        if entry == TIMING:
            super().__init__(root, TIMING, 189, '5660167fa0befbb29bd35480ab10bacd92fa892330fa444502d10f707ad5f4fb',
                             0x418c40, 0x418db8, 386, PARENT)
            self.targets = {}
            self.bindings = dict(_g_NumRacers=COUNT, _g_CurrentTrackIndex=TRACK, _g_gameSavedSettings=SAVED,
                                 _g_pGameRacerStates=RACERS, _g_raceTrackBestTimeWords=BEST,
                                 _g_nativeLastFrameTime=FRAME, _g_racePauseElapsedMilliseconds=PAUSE)
        elif entry == SCENERY:
            super().__init__(root, SCENERY, 167, SCENE, 0x418c40, 0x418c74, 386, PARENT)
            self.targets.update(_Race_InitSkidObjects=SKIDS, _Race_InitWeather=WEATHER)
            self.bindings.update(_g_sceneryGeometryRecords=GEOMETRY, _g_SceneryParticles=PARTICLES,
                                 _g_pSceneryObjectDescriptors=SLOTS, _g_sceneWorldError=MESSAGE)
            assert self.image[MESSAGE-BASE:MESSAGE-BASE+31] == b'Error while creating the world\0'
        else:
            assert entry == WEATHER
            super().__init__(root, WEATHER, 740, '95299fc76be86c2405f70a5c75eaa05ef9d5a4d0e0f4f691d962e873b6ac760e',
                             SCENERY, 0x41ce0e, 167, SCENE)
            self.runtime = locked_conversion(root, self.image)
            self.targets.update(__ftol=FTOL, _Lisa_MoveDynamicObject=MOVE, _Race_PlaySpatialSound=SOUND)
            self.bindings.update(_g_CurrentTrackIndex=TRACK, _g_WeatherType=TYPE, _g_WeatherViewportCount=VIEWS,
                                 _g_weatherTick563CF4=TICK, _g_pRainMesh_P2=FIRST, _g_weatherMesh563C30=SECOND,
                                 _g_weatherDescriptors553030=OBJECTS, _g_weatherErrorText=TEXT, _g_pGameRacerStates=RACERS,
                                 _g_weatherWords563D28=PAIR_A, _g_weatherWords563D38=PAIR_B, _g_WeatherActive=ACTIVE,
                                 _g_weatherWords525E30=FLAGS, _g_weatherVoices525E50=VOICES)
            assert self.image[TEXT-BASE:TEXT-BASE+84] == (
                b'Error, does not support more than 2 cameras!!!\n\0Error while creating the weather\0\0\0\0')

    def observe(self, code, mode, track, count, value):
        e = self.mapped((), code)
        e.reg_write(UC_X86_REG_FPCW, 0x37f)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.mem_map(BUFFER, END-BUFFER)
        e.mem_write(BUFFER, b'\xa1'*(END-BUFFER))
        e.mem_write(ARRAY, struct.pack('<ddd', 97.8, -23.125, 511.99999))
        e.mem_write(ARRAY+32, struct.pack('<ddd', 2.5, -1e25, float('nan')))
        e.mem_write(PARTICLES, b'\x99'*20000)
        for address in (OBJECTS, SLOTS, PAUSE, TYPE, FIRST, SECOND, TICK):
            e.mem_write(address, words(0xaabbccdd))
        for address in (BEST, PAIR_A, PAIR_B, ACTIVE, FLAGS, VOICES):
            e.mem_write(address, b'\x88'*16)
        for address, start in ((RACERS, ARRAY), (TRACK, track), (COUNT, count), (VIEWS, count),
                               (FRAME, value), (BYTES, value), (POOL, 3)):
            e.mem_write(address, words(start))
        for i in range(7):
            e.mem_write(SAVED+0x20f+120*i, words(0x43211234 + i, 0xc0010000 + 17*i))
        if self.entry == TIMING:
            e.mem_write(RACERS, words({'null': 0, 'split': END-0x3b8, 'cut': END-0x3cc,
                                      'overlap': RACERS-0x3b4, 'shrink': COUNT-0x3b4,
                                      'track': TRACK-0x3b4, 'clock': FRAME-0x3b4}.get(mode, BUFFER)))
        if mode == 'missing-racer':
            e.mem_write(RACERS, words(0))
        calls, events = [], []
        allocated = created = moved = voices = tracks = 0

        def external(uc, pc, size, data):
            nonlocal allocated, created, moved, voices
            n = {CALLOC: 2, CREATE: 7, LOG: 1, EXIT: 1, MOVE: 1, SOUND: 9}.get(pc, 0)
            sp = uc.reg_read(UC_X86_REG_ESP)
            args = tuple(read_word(uc, sp + 4 + j*4) for j in range(n))
            result = 0x71ab3456
            if pc == SKIDS:
                uc.mem_write(POOL, words(7))
            elif pc == CALLOC:
                allocated += 1
                result = BUFFER if self.entry == SCENERY else (MESH_A, MESH_B, BUFFER)[allocated-1]
                if mode == 'fail-' + str(allocated):
                    result = 0
                if mode == 'change-count' and allocated == 3:
                    uc.mem_write(VIEWS, words(1))
                    uc.mem_write(BYTES, words(91))
                uc.mem_write(POOL, words(5*allocated))
            elif pc == CREATE:
                created += 1
                result = 0xffffffff if mode == 'reject' and created == value else created
                if mode == 'redirect' and created == 2:
                    uc.mem_write(SLOTS if self.entry == SCENERY else OBJECTS, words(BUFFER+8192))
                    uc.mem_write(RACERS, words(ARRAY+32))
                if mode == 'clear' and created == 4:
                    uc.mem_write(SLOTS, words(0))
            elif pc == FATAL and mode == 'clear':
                uc.mem_write(SLOTS, words(BUFFER+4096))
            elif pc == MOVE:
                moved += 1
                if mode == 'single':
                    uc.mem_write(VIEWS, words(1))
            elif pc == SOUND:
                voices += 1
                result = 0xff01+voices
                if mode == 'switch' and voices == 1:
                    uc.mem_write(TYPE, words(3))
            events.append(('call', pc, args, result))
            calls.append((pc, args))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0xaaaaaaaa)
            uc.reg_write(UC_X86_REG_EDX, 0xbbbbbbbb)

        def access(uc, kind, address, size, value, op):
            nonlocal tracks
            if op == 'r':
                if address == TRACK and mode == 'changes':
                    uc.mem_write(TRACK, words((0, 4, 1)[tracks]))
                    tracks += 1
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            events.append((op, address, size, value & ((1 << (size*8))-1)))

        for pc in self.targets.values():
            if pc != FTOL:
                e.mem_write(pc, bytes([0xc3]))
                e.hook_add(UC_HOOK_CODE, external, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=BASE, end=END-1)
        faults = execute(e, self.entry if code is None else CANDIDATE)
        if code is None:
            if self.entry == TIMING:
                if mode in ('null', 'split', 'cut', 'overlap', 'bad-track'):
                    assert len(faults) == 1
                else:
                    assert not faults and read_word(e, PAUSE) == (0 if mode == 'clock' else value & 0xffffffff)
                    if mode == 'normal' and count > 0:
                        assert read_word(e, BEST) == 0x43211234 + track
                        assert read_word(e, BUFFER+0x3ac) == 0xa1a1a1a1
            elif self.entry == SCENERY:
                assert not faults and created == 200 and calls[:2] == [(SKIDS, ()), (CALLOC, (7, 6400))]
                assert calls[-1] == (WEATHER, ())
                assert read_word(e, BYTES) == (value+6400) & 0xffffffff
                if mode == 'reject':
                    assert (LOG, (MESSAGE,)) in calls and (EXIT, (1,)) in calls
                if mode == 'fail-1':
                    assert calls.count((FATAL, ())) == 201
            else:
                if mode in ('fail-1', 'fail-2', 'fail-3', 'missing-racer'):
                    assert len(faults) == 1
                else:
                    assert not faults
                if mode == 'normal':
                    assert created == moved == (max(0, count)*9 if track in (0, 4) else 0)
                    assert voices == (max(0, count) if track in (0, 1) else 0)
                if mode == 'changes':
                    assert tracks == 3 and not allocated and voices == 2 and read_word(e, TYPE) == 3
                if mode in ('reject', 'third'):
                    assert (LOG, (TEXT if mode == 'third' else TEXT+48,)) in calls and (EXIT, (1,)) in calls
        return dict(final=dict(calls=calls, faults=faults, heap=digest(e.mem_read(BUFFER, END-BUFFER)),
                               world=digest(e.mem_read(0x490000, 0x1b0000)),
                               top=e.reg_read(UC_X86_REG_FPSW) & 0x3800, control=e.reg_read(UC_X86_REG_FPCW)),
                    accesses=events)

    def compare(self, variants):
        if self.entry == TIMING:
            cases = [('normal', t, n, n*0x13131213) for t in range(7) for n in (-1, 0, 1, 2, 6)]
            cases.extend((m, 3, 2, -1) for m in ('null', 'split', 'cut', 'overlap', 'shrink', 'track', 'clock'))
            cases.append(('bad-track', 0x100000, 1, 12))
        elif self.entry == SCENERY:
            cases = [(m, 0, 1, 0xfffffff0) for m in ('normal', 'redirect', 'clear', 'fail-1')]
            cases.extend(('reject', 0, 1, i) for i in (1, 74, 200))
        else:
            cases = [('normal', t, n, 0xfffffff0) for t in (-1, 0, 1, 2, 3, 4, 5, 6) for n in (-1, 0, 1, 2)]
            cases.extend((m, 0, 2, 0x7fffffff) for m in ('changes', 'redirect', 'change-count', 'single', 'switch',
                                                         'fail-1', 'fail-2', 'fail-3', 'missing-racer'))
            cases.extend(('reject', 4, 2, i) for i in (1, 9, 10, 18))
            cases.append(('third', 4, 3, 200))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
