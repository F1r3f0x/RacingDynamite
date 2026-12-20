"""Compare menu preview snapshots and route decisions with the Windows code."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, STOP, OriginalImage, digest, execute, read_word, row, words

SAVE, TRANSITION, INIT = 0x411520, 0x411640, 0x410930
SAVE_SHA = 'c65385e40565ca7b5084efcfdeb5add6dc8ae6daf256871dd397541622b95aeb'
TRANSITION_SHA = '8c8a0961dcda67d691f9880bb39fb5076931fa254b330033cbc5ce97c4cf86be'
INIT_SHA = '17f184bddf7d3e01353e56e6e618a576d156a03ba618d30edb5d0570d56af23c'
STATE, HISTORY, PREVIOUS, ACTIVE, MODE, DEFAULT = 0x4c4fc8, 0x4c4e84, 0x4c4e40, 0x4c4e54, 0x4c4e58, 0x4931c8
COMMON = dict(_g_menuPageRuntime=STATE, _g_menuSelectionHistory=HISTORY, _g_menuVehiclePrevIndex=PREVIOUS,
              _g_menuVehiclePrevSelection=PREVIOUS + 4, _g_menuVehiclePreviewMode=MODE)
PAGE, NEXT, ITEMS, ROUTES, CALLBACK, EDITOR, PATH, END = [0x710000 + n * 512 for n in range(8)]
REFRESH, ALLOC, DELTA = 0x411b40, 0x4694b0, 0x4115b0


class SaveOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, SAVE, 106, SAVE_SHA, INIT, 0x4109b0, 149, INIT_SHA)
        for address, size in ((PREVIOUS, 8), (ACTIVE, 6), (HISTORY, 68), (STATE, 882)):
            assert self.image[address - BASE:address - BASE + size] == bytes(size)
        self.bindings = COMMON
        self.targets = {}

    def observe(self, code, seed, stop=None, caller=False):
        e = self.mapped((), code, caller)
        e.mem_map(PAGE, 4096)
        e.mem_write(STATE + 0x110, words(PAGE))
        e.mem_write(PAGE + 16, words(ITEMS, 1))
        e.mem_write(STATE + 0x178, words(*(i * 97 + seed for i in range(16))))
        e.mem_write(HISTORY + 4, words(*(i * 73 - seed for i in range(16))))
        e.mem_write(STATE + 0x2d0, words(seed ^ 456, seed + 3))
        e.mem_write(STATE + 0x104, words(seed - 10))
        e.mem_write(PREVIOUS, words(seed + 1, seed - 1))
        e.mem_write(MODE, words(seed ^ 0xa5a5))
        e.mem_write(STATE + 0x2d8, b'\xa5' * 154)
        trace = []

        def allocate(uc, pc, width, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            trace.append(('allocate', read_word(uc, sp + 4)))
            uc.reg_write(UC_X86_REG_EAX, NEXT)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & ((1 << (8 * size)) - 1)))
            if stop == len(trace):
                uc.emu_stop()

        e.hook_add(UC_HOOK_CODE, allocate, begin=ALLOC, end=ALLOC)
        for base, end in ((PREVIOUS, STATE + 0x371), (PAGE, PAGE + 4095)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=base, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=base, end=end)
        entry = INIT if caller else SAVE if code is None else CANDIDATE
        if stop:
            e.emu_start(entry, STOP, count=1000)
            assert len(trace) == stop
        else:
            assert not execute(e, entry)
        result = e.reg_read(UC_X86_REG_EAX) if caller else None
        if code is None and not stop:
            expected = (e.mem_read(STATE + 0x178, 64) + e.mem_read(HISTORY + 4, 64) +
                        e.mem_read(STATE + 0x2d0, 4) + e.mem_read(PREVIOUS, 4) +
                        e.mem_read(STATE + 0x2d4, 4) + e.mem_read(STATE + 0x104, 4) +
                        e.mem_read(PREVIOUS + 4, 4) + e.mem_read(MODE, 2))
            assert e.mem_read(STATE + 0x2d8, 150) == expected
            assert read_word(e, STATE + 0x36e) == (1 if caller else 0xa5a5a5a5)
            if caller:
                assert result == 1 and read_word(e, STATE + 0x358) == PAGE
            else:
                assert len(trace) == 76
        return dict(final=dict(result=result, state=digest(e.mem_read(PREVIOUS, 0x500)),
                               page=digest(e.mem_read(PAGE, 4096))), accesses=trace)

    def compare(self, variants):
        cases = [(seed, None, caller) for seed in (0, 1, -1, 0x7fffffff, 0x80000000, 0x12345678)
                 for caller in (False, True)]
        cases += [(0x15793, stop) for stop in (*range(1, 5), *range(61, 77))]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]


class TransitionOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, TRANSITION, 792, TRANSITION_SHA, INIT, 0x4109a8, 149, INIT_SHA)
        assert digest(self.image[DEFAULT - BASE:DEFAULT - BASE + 256]) == (
            '50b34d8e57bdc85c5dac1193901cc49f1b209e1b5eb85e1b5972f49e6ba32061')
        self.bindings = dict(COMMON, _g_menuActiveKeys=ACTIVE, _g_menuDefaultKeys=DEFAULT)
        self.targets = dict(_Menu_SaveVehiclePreviewState=SAVE, _Menu_RefreshWidgetSprite=REFRESH)

    def observe(self, code, mode, direction=0, depth=0, value=0):
        caller = mode == 'init'
        args = () if caller else (0xa5a50000 | (direction & 0xffff),)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, 4096)
        e.mem_write(PAGE + 8, words(0, 3, ITEMS, 1))
        e.mem_write(NEXT + 8, words(PATH + 300, 2, ITEMS, 2))
        e.mem_write(ITEMS + 28 + 26, struct.pack('<H', mode != 'disabled'))
        e.mem_write(STATE + 0x104, words(1))
        e.mem_write(STATE + 0x110, words(PAGE, ROUTES + 160))
        e.mem_write(STATE + 0x120, words(ROUTES + 180, ROUTES, 0 if mode in ('none', 'init') else 2))
        e.mem_write(STATE + 0x13c, words(value & 1))
        e.mem_write(STATE + 0x2d0, words(PAGE, depth))
        e.mem_write(STATE + 0x178, words(*([NEXT] * 16)))
        e.mem_write(HISTORY + 4, words(*([2] * 16)))
        e.mem_write(ROUTES + 160, words(0 if mode == 'null' else CALLBACK))
        e.mem_write(ROUTES + 180, words(PAGE, NEXT))
        e.mem_write(ROUTES, words(11))
        destination = -1 if mode in ('callback', 'null', 'change') else 1
        criterion = 3 if mode == 'reject' else 0 if mode == 'wild' else 2
        e.mem_write(ROUTES + 64 + depth * 4, struct.pack('<hh', criterion, destination))
        if mode in ('editor', 'ignore', 'truncated'):
            text = END + 510 if mode == 'truncated' else PATH
            e.mem_write(ITEMS + 28 + 22, words(EDITOR))
            e.mem_write(EDITOR + 4, words(text))
            e.mem_write(EDITOR + 20, words(1 if mode == 'ignore' else 2))
            e.mem_write(text, b'XY' if mode == 'truncated' else b'A' * value + b'\0')
        trace, events = [], []

        def service(uc, pc, size, opaque):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b, c = struct.unpack('<III', uc.mem_read(sp + 4, 12))
            result = 1
            if pc == SAVE:
                events.append(('save',))
                trace.append(events[-1])
                return
            if pc == REFRESH:
                events.append(('refresh', a, b, c))
                if mode == 'refresh' and not a and not b:
                    uc.mem_write(STATE + 0x104, words(0))
                    uc.mem_write(PAGE + 12, words(1))
            elif pc == CALLBACK:
                events.append(('callback', a, b, read_word(uc, STATE + 0x358)))
                if mode == 'change':
                    uc.mem_write(STATE + 0x2d0, words(NEXT, 2))
            else:
                events.append(('alloc', a))
                result = END
            trace.append(events[-1])
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & ((1 << (size * 8)) - 1)))

        for base, end in ((PREVIOUS, STATE + 0x371), (PAGE, PAGE + 4095)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=base, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=base, end=end)
        for address in (CALLBACK, REFRESH, SAVE, ALLOC):
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        entry = INIT if caller else TRANSITION if code is None else CANDIDATE
        faults = execute(e, entry, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert bool(faults) == (mode == 'truncated')
            if mode == 'editor':
                assert e.mem_read(STATE, value + 1) == b'A' * value + b'\0'
                assert read_word(e, STATE + 0x174) == value
            if mode == 'callback':
                assert events[:2] == [('save',), ('callback', 0, 0xfffffffa if direction < 0 else 6, PAGE)]
            if direction < 0 and depth == 0:
                assert result == 0 and read_word(e, STATE + 0x16c) == 1
            if mode in ('forward', 'wild'):
                assert result == 1 and read_word(e, STATE + 0x178 + (depth + 1) * 4) == NEXT
                assert read_word(e, STATE + 0x2d4) == depth + direction
            if mode == 'init':
                assert result == 1 and read_word(e, ACTIVE) == DEFAULT
            if mode == 'none' and direction < 0 and depth:
                assert read_word(e, STATE + 0x2d0) == NEXT
                assert read_word(e, STATE + 0x104) == (2 if value else 0)
            if mode == 'refresh':
                assert events == [('refresh', 0, 0, 0), ('refresh', 0, 1, 0)]
        return dict(final=dict(result=result, faults=faults, events=events, state=digest(e.mem_read(PREVIOUS, 0x500)),
                               page=digest(e.mem_read(PAGE, 4096))), accesses=trace)

    def compare(self, variants):
        cases = [(mode, d, depth, keep) for mode, d in (('forward', 1), ('wild', 2), ('none', -1),
                 ('callback', -1), ('callback', 0), ('callback', 1), ('reject', 1))
                 for depth in (1, 2, 7, 15) for keep in (0, 1)]
        cases += [('editor', 0, 0, n) for n in (0, 1, 2, 3, 4, 9, 254, 255, 256, 259, 264, 268)]
        cases += [('init',), ('disabled', 1), ('none', -1), ('none', -2, 2), ('none', 1),
                  ('null', 1), ('change', -1, 1), ('change', 0), ('ignore',), ('refresh',), ('truncated',)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
