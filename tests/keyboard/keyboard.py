"""Observe buffered keyboard polling, display-mode reinitialization and race input."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP

from table_init.contract import BASE, STACK, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

POLL, REINIT, TICK = 0x455ef0, 0x455eb0, 0x420e60
DELAY, INTERVAL, ACTIVE, PERIOD, FRAME, EPOCH = 0x50df64, 0x50e274, 0x4ba65c, 0x50e67c, 0x49373c, 0x50e268
HELD, PRESS, EDGE, LATCH, COUNTERS = 0x50de60, 0x50df68, 0x50e068, 0x50e168, 0x50e278
DEVICE, ACQUIRED, DISPATCH, QUEUE = 0x50e26c, 0x50e270, 0x4560c0, 0x4560e0
PAUSE, INDEX, PLAYERS, JOY, KEYS, CONTROL = 0x494990, 0x5285c0, 0x552ffc, 0x441390, 0x421bc0, 0x442030
BUFFER, VTBL, FETCH, ACQUIRE = 0x700000, 0x700100, 0x710000, 0x710010
LOST = 0x8007001e


class Keyboard(OriginalImage):
    def __init__(self, root, entry):
        self.entry = entry
        if entry == POLL:
            super().__init__(root, POLL, 376, 'ac1bfc5738cf5a68eef9491b90049eb23453052f9350d545c82586248ec92f33',
                             0x456160, 0x456160, 19, '2d1dd1ad615325f87eae45141b3a1d7f53a09f9d2646d1adcd17f93e16c76f58')
            self.targets = dict(_Input_DispatchKeyNative=DISPATCH, _Input_QueueCharacterNative=QUEUE)
            self.bindings = dict(_g_nativeRepeatCounters=COUNTERS, _g_nativeKeyboardHeld=HELD,
                                 _g_nativeRepeatDelay=DELAY, _g_nativeRepeatInterval=INTERVAL,
                                 _g_nativeRepeatEpoch=EPOCH, _g_nativeLastFrameTime=FRAME,
                                 _g_nativeKeyboardPressEvents=PRESS, _g_nativeKeyboardPressEdges=EDGE,
                                 _g_nativeKeyboardPressLatch=LATCH, _g_nativeKeyboardDevice=DEVICE,
                                 _g_nativeKeyboardAcquired=ACQUIRED)
        elif entry == REINIT:
            super().__init__(root, REINIT, 57, 'f6c11630f036e58381a9b2998e2a447b4089fbaa272abc80f77b81bdc2acdc2d',
                             0x404610, 0x40465f, 290, 'f700152c6fb9fc9e1952464ea062ee0dbeba544a3cea1323b659c706019c04ff')
            second = 0x4046aa - BASE
            assert self.image[second] == 0xe8
            assert int.from_bytes(self.image[second+1:second+5], 'little', signed=True) + 0x4046af == REINIT
            self.targets = dict(_Input_InitNative=0x455ac0, _Input_InitTimedNative=0x455c60)
            self.bindings = dict(_g_nativeRepeatDelay=DELAY, _g_nativeRepeatInterval=INTERVAL,
                                 _g_nativeInputTimerActive=ACTIVE, _g_nativeInputPeriod=PERIOD)
        else:
            assert entry == TICK
            super().__init__(root, TICK, 65, '11117019f4090d79980c6c485abc0fcb7ba801ce45f2d798000f35b063151424',
                             0x4172b0, 0x41789d, 2664, 'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2')
            self.targets = dict(_Input_PollJoystickControls=JOY, _Input_ApplyKeyboardVehicleControls=KEYS, _Race_ApplyVehicleControlSink=CONTROL)
            self.bindings = dict(_g_racePaused=PAUSE, _g_ActiveVehicleIndex=INDEX, _g_pGamePlayers=PLAYERS)

    def observe(self, code, change, flag, value, index):
        e = self.mapped((), code)
        e.mem_map(BUFFER, 4096)
        e.mem_map(FETCH, 4096)
        e.mem_write(BUFFER, words(VTBL, VTBL))
        e.mem_write(VTBL+0x1c, words(ACQUIRE))
        e.mem_write(VTBL+0x28, words(FETCH))
        for address, v in ((FRAME, 25), (EPOCH, 10), (DELAY, 10), (INTERVAL, 7), (ACTIVE, flag),
                           (PERIOD, index), (PAUSE, flag), (INDEX, index), (ACQUIRED, 1), (DEVICE, BUFFER)):
            e.mem_write(address, words(v))
        if self.entry == TICK:
            base = (BUFFER+512-76*index) & 0xffffffff
            e.mem_write(PLAYERS, words(0 if change == 'null' else base))
            e.mem_write(BUFFER+520, words(value))
        elif self.entry == POLL:
            for key, state, count in ((0, 1, 1), (1, 1, 2), (2, 1, 99), (3, 2, 23),
                                      (30, 0, 0), (253, 255, 0), (255, 1, 0x7ffffffe)):
                e.mem_write(HELD+key, bytes([state]))
                e.mem_write(COUNTERS+key*4, words(count))
            e.mem_write(LATCH+4, b'\xff')
            if change == 'wrap':
                e.mem_write(INTERVAL, words(0x7fffffff))
                e.mem_write(EPOCH, words(0xfffffff7))
            elif change == 'null':
                e.mem_write(DEVICE, words(0))
        calls, events = [], []
        records = count = dispatched = intervals = 0

        def external(uc, pc, size, data):
            nonlocal records, count, dispatched
            n = {FETCH: 5, ACQUIRE: 1, DISPATCH: 2, QUEUE: 2, 0x455ac0: 2, 0x455c60: 3, CONTROL: 4}.get(pc, 0)
            sp = uc.reg_read(UC_X86_REG_ESP)
            args = tuple(read_word(uc, sp+4+i*4) for i in range(n))
            result = 0x7abcdef0
            if pc == FETCH:
                device, size, records, count, flags = args
                assert sp+24 <= count and count+4 == records and records+512 <= STACK
                args = (device, size, 'records', read_word(uc, count), flags)
                result = flag
                uc.mem_write(count, words(index))
                for i in range(max(0, index)):
                    key, bits = ((0x11e, 0x80), (30, 0), (4, 0x81), (2, 0x80),
                                 (0xffffffff, 0x100), (0, 0x80))[i % 6]
                    uc.mem_write(records+16*i, words(key, bits, i, i+100))
                uc.mem_write(DEVICE, words(0 if change == 'missing' else BUFFER+4))
                uc.mem_write(FRAME, words(38))
            elif pc == ACQUIRE:
                result = value
            elif pc == DISPATCH:
                if change == 'rewrite' and args[0]:
                    uc.mem_write(records+16*dispatched, words(0x120))
                if change == 'shorten':
                    uc.mem_write(count, words(1))
                uc.mem_write(FRAME, words(50+dispatched))
                dispatched += 1
            elif pc == JOY:
                uc.mem_write(PAUSE, words(1))
                uc.mem_write(PLAYERS, words(0))
            elif self.entry == REINIT:
                result = value
                uc.mem_write(ACTIVE, words(0))
            calls.append((pc, args, result))
            events.append(('call', pc, args, result))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0xaaaaaaaa)
            uc.reg_write(UC_X86_REG_EDX, 0xbbbbbbbb)

        def access(uc, kind, address, size, value, op):
            nonlocal intervals
            if op == 'r':
                if address == INTERVAL and change == 'live':
                    intervals += 1
                    uc.mem_write(INTERVAL, words(3 * intervals))
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            events.append((op, address, size, value & ((1 << (size*8))-1)))

        def read_batch(uc, kind, address, size, value, data):
            if count and count <= address < records+512:
                value = int.from_bytes(uc.mem_read(address, size), 'little')
                events.append(('batch', address-count, size, value))

        e.hook_add(UC_HOOK_MEM_READ, read_batch, begin=STACK-2048, end=STACK-1)
        for pc in (*self.targets.values(), FETCH, ACQUIRE):
            e.mem_write(pc, {FETCH: b'\xc2\x14\x00', ACQUIRE: b'\xc2\x04\x00'}.get(pc, b'\xc3'))
            e.hook_add(UC_HOOK_CODE, external, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=BASE, end=BUFFER+4095)
        faults = execute(e, self.entry if code is None else CANDIDATE)
        result = e.reg_read(UC_X86_REG_EAX) if self.entry == REINIT else None
        if code is None:
            if self.entry == REINIT:
                assert not faults and result == 1
                expected = (0x455c60, (index, 10, 7), value) if flag else (0x455ac0, (10, 7), value)
                assert calls == [expected]
            elif self.entry == TICK:
                if flag:
                    assert not faults and calls[0][:2] == (CONTROL, (0, 0, 0, 0))
                elif change == 'null':
                    assert faults and not calls
                else:
                    assert not faults and [c[0] for c in calls] == ([JOY, KEYS] if value > 0 else [KEYS])
            else:
                assert bool(faults) == (change in ('null', 'missing'))
                if change == 'normal':
                    assert read_word(e, COUNTERS) == 16
                    assert read_word(e, COUNTERS+4) == 10
                    assert read_word(e, COUNTERS+8) == 107
                    assert read_word(e, COUNTERS+12) == 23
                if change != 'null':
                    assert calls[0][1] == (BUFFER, 16, 'records', 32, 0)
                if flag == LOST and change != 'missing':
                    assert calls[1][1] == (BUFFER+4,) and read_word(e, EPOCH) == 10
                    assert read_word(e, ACQUIRED) == (value >= 0)
                elif not faults:
                    assert dispatched == (1 if change == 'shorten' else max(0, index) if flag in (0, 1) else 0)
                    if change == 'rewrite':
                        assert calls[2][:2] == (QUEUE, (1, 32))
                    assert read_word(e, EPOCH) == (49+dispatched if dispatched else 38)
        return dict(final=dict(calls=calls, faults=faults, result=result, state=digest(e.mem_read(0x490000, 0x1b0000))),
                    accesses=events)

    def compare(self, variants):
        if self.entry == POLL:
            cases = [(c, hr, 0, n) for hr in (0, 1) for n in (-1, 0, 1, 6, 32) for c in ('normal', 'live', 'wrap')]
            cases.extend((c, hr, 0, 6) for hr in (0, 1) for c in ('rewrite', 'shorten'))
            cases.extend(('lost', LOST, r, 4) for r in (-1, -2147483648, 0, 1))
            cases.extend(('skip', hr, 0, 3) for hr in (2, 0x8007001f, 0xffffffff))
            cases.extend([('null', 0, 0, 0), ('missing', LOST, 0, 0)])
        elif self.entry == REINIT:
            cases = [('setup', active, result, period) for active in (0, 1, -1)
                     for result in (0, 1, -1) for period in (0, 16, 0xffffffff)]
        else:
            cases = [('input', 0, device, i) for device in (-2147483648, -1, 0, 1, 2, 3, 2147483647)
                     for i in (0, 1, 5, 0x80000000, 0xffffffff)]
            cases.extend(('null', pause, 0, 0) for pause in (0, 1, -1, 2))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
