"""Compare renderer teardown and the game's final resource cleanup."""
from unicorn import UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP

from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, STOP, OriginalImage, digest, execute, read_word, row, words

RELEASE, MENU, FREE = 0x446c30, 0x4038f0, 0x4693b0
LIST, COUNT, TOUCH, ITERATION, SCENE = 0x63c5d0, 0x63c5d4, 0x63c5b0, 0x49c9bc, 0x49c9ac
ARRAY, OTHER, END = 0x710000, 0x710100, 0x711000
CLEANUP, SHUTDOWN = 0x420b70, 0x417e90
HANDLES, CURSOR, TOTAL, SAMPLES, POOL = 0x54f960, 0x552d84, 0x494988, 0x49498c, 0x5530e8
MESSAGE = 0x499174
FORMAT = '??_C@_0DK@BNPE@Ignition?5has?5been?5shutdown?5norma@'
TEXT = b'Ignition has been shutdown normaly. Average framerate:%d\n\0'


def record(e, trace, data, calls, callback, change=None):
    def access(uc, kind, address, size, value, op):
        assert size == 4
        value = read_word(uc, address) if op == 'read' else value & 0xffffffff
        trace.append((op, address, value))
        if change:
            change(uc, op, address)

    def child(uc, pc, size, name):
        sp = uc.reg_read(UC_X86_REG_ESP)
        argc = {'_free': 1, '_Gfx_HandleOpDispatch': 2, '_Log_Printf': 2, '_Mem_DestroyPool': 1}
        args = [read_word(uc, sp + 4 + 4*i) for i in range(argc.get(name, 0))]
        trace.append((name, *args))
        callback(uc, name, args)
        uc.reg_write(UC_X86_REG_EAX, 0x81729364)
        uc.reg_write(UC_X86_REG_ECX, 0xc1c2c3c4)
        uc.reg_write(UC_X86_REG_EDX, 0xd1d2d3d4)

    for start, end in data:
        e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)
    for name, address in calls.items():
        e.mem_write(address, b'\xc3')
        e.hook_add(UC_HOOK_CODE, child, name, begin=address, end=address)


class ReleaseOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, RELEASE, 104, 'af9b2e35aeac64dfed46aadf385099bd8e2008e2f0154901e84aa86d628f3fbc',
                         MENU, 0x403921, 527, 'c213416148262b3146507cf1e079e0a164c40a5ee514c00476f2a2015343c950')
        self.targets = {'_free': FREE}
        self.bindings = dict(_g_lisaOwnedAllocations=LIST, _g_lisaOwnedAllocationCount=COUNT,
                             _g_lisaMemoryTouchWordCount=TOUCH, _g_lisaMemoryTouchIteration=ITERATION,
                             _g_lisaSceneResetState=SCENE)
        for address in self.bindings.values():
            assert self.image[address - BASE:address - BASE + 4] == words(int(address == ITERATION))

    def linked_body(self, raw):
        return bind_body(Coff(raw).function('_Lisa_FreeEngineMemory'), CANDIDATE, self.targets, self.bindings)

    def observe(self, code, mode, count, mask):
        e = self.mapped((), code)
        e.mem_map(ARRAY, END - ARRAY)
        items = [0x780000 + 16*i if mask & (1 << i) else 0 for i in range(6)]
        e.mem_write(ARRAY, words(*items))
        e.mem_write(OTHER, words(77, 88, 99, 111, 122, 133))
        e.mem_write(END - 4, words(items[0]))
        array = {'null': 0, 'short': END - 4, 'bad': END}.get(mode, ARRAY)
        e.mem_write(LIST, words(array, count))
        for address in (TOUCH, ITERATION, SCENE):
            e.mem_write(address, words(123))
        trace, freed = [], []

        def change(uc, op, address):
            if mode == 'cached' and address == ARRAY and op == 'read':
                uc.mem_write(LIST, words(OTHER, 0))

        def callback(uc, name, args):
            freed.append(args[0])
            if len(freed) == 1:
                updates = {'grow': (OTHER, 5), 'shrink': (ARRAY, 1), 'swap': (OTHER, 3),
                           'clear': (0, 0), 'drop': (0, 3), 'fault': (END - 4, 3)}
                if mode in updates:
                    uc.mem_write(LIST, words(*updates[mode]))

        data = [(a, a + 3) for a in self.bindings.values()]
        record(e, trace, data + [(ARRAY, END - 1)], self.targets, callback, change)
        faults = execute(e, RELEASE if code is None else CANDIDATE)
        state = [read_word(e, a) for a in self.bindings.values()]
        if code is None:
            assert bool(faults) == (mode in ('drop', 'fault', 'short', 'bad'))
            if not faults:
                assert state == [0, 0, 0, 1, 0]
            if mode == 'normal':
                assert freed == [v for v in items[:max(0, count)] if v] + [array]
            if mode == 'cached':
                assert freed == [items[1], OTHER]
            if mode == 'grow':
                assert freed == [items[0], 88, 99, 111, 122, OTHER]
            if mode == 'clear':
                assert freed == [items[0], 0]
        return dict(final=dict(faults=faults, state=state, freed=freed, memory=digest(e.mem_read(ARRAY, 4096))),
                    accesses=trace)

    def compare(self, variants):
        cases = [('normal', count, mask) for count in (-2147483648, -1, 0, 1, 2, 4, 6)
                 for mask in (0, 1, 2, 17, 42, 63)]
        cases += [(mode, 3, 63) for mode in ('null', 'short', 'bad', 'shrink', 'swap', 'clear', 'fault', 'drop')]
        cases += [('grow', 1, 1), ('cached', 3, 6)]
        return [row('-'.join(map(str, case)), self.observe(None, *case),
                    {key: self.observe(code, *case) for key, code in variants.items()}) for case in cases]


class CleanupOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, CLEANUP, 130, 'f2025078735e3667dfcde47cb6da7f80639335d9865dbdd8f894ef24566ac291',
                         SHUTDOWN, SHUTDOWN, 8, '2620d36c50712bde0380c5fafff9f1a14cd0efed596e6a107823739cbb966aa2')
        self.targets = dict(_Audio_StopCD=0x457fc0, _Audio_CloseCD=0x4580a0, _Joystick_ShutdownDevices=0x459d30,
                            _Menu_FreeBackground=0x401840, _Gfx_HandleOpDispatch=0x456d40, _Log_Printf=0x45b5c0,
                            _Log_Shutdown=0x45b590, _Mem_DestroyPool=0x45b080)
        self.bindings = dict(_g_gameSysGfxHandles=HANDLES, _g_gameMouseCursorHandle=CURSOR,
                             _g_frameRateSampleCount=SAMPLES, _g_frameRateEstimateSum=TOTAL, _g_gameMainPoolId=POOL)
        for address in self.bindings.values():
            assert self.image[address - BASE:address - BASE + 4] == words(0), hex(address)
        assert self.image[0x59d30:0x59d33] == bytes.fromhex('33 c0 c3')  # Joystick stub returns zero.
        self.bindings[FORMAT] = MESSAGE
        assert self.image[MESSAGE - BASE:MESSAGE - BASE + len(TEXT)] == TEXT

    def observe(self, code, mode, total, count):
        e = self.mapped((), code)
        e.mem_write(HANDLES, words(31, 22, 0, 4))
        e.mem_write(CURSOR, words(18))
        e.mem_write(TOTAL, words(total, count))
        e.mem_write(POOL, words(-77))
        trace, handles, outputs = [], [], []

        def callback(uc, name, args):
            if name == '_Gfx_HandleOpDispatch':
                handles.append(args[1])
                if mode == 'live':
                    if len(handles) == 1:
                        uc.mem_write(HANDLES + 4, words(100))
                        uc.mem_write(CURSOR, words(77))
                    if len(handles) == 5:
                        uc.mem_write(TOTAL, words(-61, 3))
            if name == '_Log_Printf':
                assert args[0] == MESSAGE
                outputs.append(args[1])
            if mode == 'pool' and name == '_Log_Shutdown':
                uc.mem_write(POOL, words(29))

        def change(uc, op, address):
            if mode == 'replace' and op == 'read' and address == TOTAL:
                uc.mem_write(SAMPLES, words(8))

        record(e, trace, [(HANDLES, HANDLES + 15), (CURSOR, CURSOR + 3),
                          (TOTAL, SAMPLES + 3), (POOL, POOL + 3)], self.targets, callback, change)
        entry = CLEANUP if code is None else CANDIDATE
        if total == -2147483648 and count == -1:
            faults = []

            def interrupt(uc, number, data):
                faults.append(number)
                uc.emu_stop()

            e.hook_add(UC_HOOK_INTR, interrupt)
            e.emu_start(entry, STOP, count=1000)
            assert faults == [0] and not outputs
            result = None
        else:
            faults = execute(e, entry)
            assert not faults
            result = e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert handles == ([31, 100, 0, 4, 77] if mode == 'live' else [31, 22, 0, 4, 18])
            if mode == 'live':
                total, count = -61, 3
            assert read_word(e, SAMPLES) == (count or 1) & 0xffffffff
            if not faults:
                assert outputs == [int(total / (count or 1)) & 0xffffffff]
                assert trace[-1] == ('_Mem_DestroyPool', 29 if mode == 'pool' else 0xffffffb3)
                assert result == 0x81729364
        return dict(final=dict(result=result, faults=faults, samples=read_word(e, SAMPLES),
                               total=read_word(e, TOTAL), outputs=outputs, handles=handles,
                               pool=read_word(e, POOL)), accesses=trace)

    def compare(self, variants):
        cases = [('normal', total, count) for total in (-2147483648, -101, 0, 101, 2147483647)
                 for count in (-2147483648, -3, -1, 0, 1, 7, 2147483647)]
        cases += [(mode, 555, count) for mode in ('pool', 'live', 'replace') for count in (-3, 0, 7)]
        return [row('-'.join(map(str, case)), self.observe(None, *case),
                    {key: self.observe(code, *case) for key, code in variants.items()}) for case in cases]
