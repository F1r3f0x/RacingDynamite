"""DirectInput setup with controlled COM methods and a multimedia timer."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP

from table_init.contract import BASE, STACK, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

INIT, TIMED, REINIT, CALLBACK = 0x455ac0, 0x455c60, 0x455eb0, 0x456160
API, LIBRARY, FORMAT, GUID, INSTANCE, WINDOW = 0x478778, 0x50df60, 0x478760, 0x479548, 0x4c5398, 0x4c539c
CREATE, SETUP, LEVEL, PROPERTY, ACQUIRE, TIMER = range(0x710000, 0x710060, 16)
HEAP, VTABLE, OBJECT = 0x700000, 0x700100, 0x700010
DELAY, INTERVAL, ACTIVE, PERIOD, FRAME, EPOCH = 0x50df64, 0x50e274, 0x4ba65c, 0x50e67c, 0x49373c, 0x50e268
HELD, PRESS, EDGE, LATCH, COUNTERS = 0x50de60, 0x50df68, 0x50e068, 0x50e168, 0x50e278
DEVICE, ACQUIRED, RING, CURSOR, END = 0x50e26c, 0x50e270, 0x50de18, 0x50de10, 0x50de58
IDENTIFIER, IMPORT = 0x4ba658, 0x64c474


class Open(OriginalImage):
    def __init__(self, root, entry):
        self.entry = entry
        timed = entry == TIMED
        extent, site, body = {
            INIT: (406, 0x455edb, 'cf2e4a6c7b8596487d881bf18519ca764fcdfc408e3b4411252c92e6a61aa174'),
            TIMED: (436, 0x455ecd, '6ade6c95c919cb9ea6d550e552623c057dbefcdef7b325d552d883a7ad782efe')
        }[entry]
        super().__init__(root, entry, extent, body, REINIT, site, 57,
                         'f6c11630f036e58381a9b2998e2a447b4089fbaa272abc80f77b81bdc2acdc2d')
        self.targets = {'_DirectInputCreateA@16': API}
        self.bindings = dict(_g_nativeKeyboardDeviceGuid=GUID, _g_nativeKeyboardFormat=FORMAT,
                             _g_nativeWindowInstance=INSTANCE, _g_nativeWindow=WINDOW, _g_nativeDirectInput=LIBRARY,
                             _g_nativeKeyboardDevice=DEVICE, _g_nativeKeyboardAcquired=ACQUIRED,
                             _g_nativeCharacterQueue=RING, _g_nativeCharacterQueueCursor=CURSOR,
                             _g_nativeCharacterQueueEnd=END, _g_nativeRepeatCounters=COUNTERS,
                             _g_nativeKeyboardHeld=HELD, _g_nativeRepeatDelay=DELAY, _g_nativeRepeatInterval=INTERVAL,
                             _g_nativeRepeatEpoch=EPOCH, _g_nativeLastFrameTime=FRAME,
                             _g_nativeKeyboardPressEvents=PRESS, _g_nativeKeyboardPressEdges=EDGE,
                             _g_nativeKeyboardPressLatch=LATCH, _g_nativeInputTimerActive=ACTIVE,
                             _g_nativeInputTimerId=IDENTIFIER)
        if timed:
            self.bindings.update({'_Input_TimerCallbackNative@20': CALLBACK, '_g_nativeInputPeriod': PERIOD,
                                  '__imp__timeSetEvent@20': IMPORT})

    def observe(self, code, stop, reply, change, period):
        timed = self.entry == TIMED
        params = (0xfffffffe, 0x76543210)
        args = (period, *params) if timed else params
        e = self.mapped(args, code)
        e.mem_map(HEAP, 4096)
        e.mem_map(CREATE, 4096)
        e.mem_write(IMPORT, words(TIMER))
        e.mem_write(HEAP, words(VTABLE))
        e.mem_write(VTABLE+12, words(CREATE))
        for i in range(6):
            e.mem_write(OBJECT+4*i, words(VTABLE))
        for offset, method in ((0x18, PROPERTY), (0x1c, ACQUIRE), (0x2c, SETUP), (0x34, LEVEL)):
            e.mem_write(VTABLE+offset, words(method))
        e.mem_write(INSTANCE, words(0x401234, 0x12345678))
        e.mem_write(CURSOR, b'\x77'*(PERIOD+4-CURSOR))
        e.mem_write(IDENTIFIER, words(90, 11))
        e.mem_write(FRAME, words(0xabcdef01))
        events, calls = [], []
        methods = {API: 4, CREATE: 4, SETUP: 2, LEVEL: 3, PROPERTY: 3, ACQUIRE: 1, TIMER: 5}

        def external(uc, pc, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a = tuple(read_word(uc, sp+4+i*4) for i in range(methods[pc]))
            result = reply if pc == stop else (91 if pc == TIMER else 0)
            if pc == API:
                uc.mem_write(a[2], words(0 if change == 'no-api' else HEAP))
            elif pc == CREATE:
                assert sp+20 <= a[1] <= STACK-16
                guid = bytes(uc.mem_read(a[1], 16))
                a = (a[0], guid.hex(), a[2], a[3])
                uc.mem_write(a[2], words(0 if change == 'no-device' else OBJECT))
            elif pc == PROPERTY:
                assert sp+16 <= a[2] <= STACK-20
                a = (a[0], a[1], struct.unpack('<5I', uc.mem_read(a[2], 20)))
            if pc == SETUP:
                uc.mem_write(WINDOW, words(0x56781234))
            if pc == ACQUIRE:
                uc.mem_write(FRAME, words(517))
            if change == 'swap' and pc in (SETUP, LEVEL, PROPERTY):
                uc.mem_write(DEVICE, words(a[0]+4))
            if pc == TIMER and change == 'callback':
                uc.mem_write(ACTIVE, words(0))
            calls.append((pc, a, result))
            events.append(('call', pc, a, result))
            uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
            uc.reg_write(UC_X86_REG_ECX, 0xaaaaaaaa)
            uc.reg_write(UC_X86_REG_EDX, 0xbbbbbbbb)

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            events.append((op, address, size, value & ((1 << (size*8))-1)))

        for pc, n in methods.items():
            e.mem_write(pc, b'\xc2'+struct.pack('<H', n*4))
            e.hook_add(UC_HOOK_CODE, external, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=BASE, end=HEAP+4095)
        faults = execute(e, self.entry if code is None else CANDIDATE, args)
        result = e.reg_read(UC_X86_REG_EAX) if not faults else None
        if code is None:
            assert calls[0][1] == (0x401234, 0x300, LIBRARY, 0)
            if len(calls) > 1:
                assert calls[1][1] == (HEAP, self.image[GUID-BASE:GUID-BASE+16].hex(), DEVICE, 0)
            assert bool(faults) == (change in ('no-api', 'no-device'))
            if not faults and stop in (API, CREATE, SETUP, LEVEL, PROPERTY):
                assert result == 0 and calls[-1][0] == stop and read_word(e, EPOCH) == 0x77777777
            elif not faults:
                assert calls[4][1][1:] == (1, (20, 16, 0, 0, 32))
                assert read_word(e, ACQUIRED) == (stop != ACQUIRE or reply >= 0)
                assert read_word(e, EPOCH) == 517 and read_word(e, CURSOR) == RING
                assert (read_word(e, DELAY), read_word(e, INTERVAL)) == params
                if timed:
                    assert calls[-1][1] == (period, period, CALLBACK, 0, 1)
                    assert read_word(e, ACTIVE) == (change != 'callback')
                    assert result == (calls[-1][2] != 0)
                else:
                    assert not read_word(e, ACTIVE) and not read_word(e, IDENTIFIER) and result == 1
        return dict(final=dict(calls=calls, faults=faults, result=result, state=digest(e.mem_read(0x490000, 0x1b0000))),
                    accesses=events)

    def compare(self, variants):
        cases = [(pc, hr, 'stop', 10) for pc in (API, CREATE, SETUP, LEVEL, PROPERTY, ACQUIRE)
                 for hr in (-1, -2147483648, 1)]
        cases.extend((0, 0, c, 0) for c in ('normal', 'no-api', 'no-device', 'swap'))
        if self.entry == TIMED:
            cases.extend((TIMER, result, c, p) for result in (0, 42) for p in (0, 10, 0xffffffff)
                         for c in ('normal', 'callback'))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
