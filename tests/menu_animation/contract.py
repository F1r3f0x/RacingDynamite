"""Check the live triangle translations and the scenery timer's group dispatch."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

MOVE, FRAME, CALL = 0x401F00, 0x434190, 0x434252
GROUPS, INDEX, NOTICES = 0x47C044, 0x47C048, 0x552F24
TRACK, TIMER, PERIODS, STEP = 0x552FC4, 0x563D64, 0x498480, 0x47A430
INTERVALS = (6, 20, 2, 4, 12, 9, 12)
DATA = {'_g_menuGroups': GROUPS, '_g_menuGroupCount': INDEX}
PAGE, END = 0x710000, 0x712000
GROUP, OTHER, COORDS, LAYERS = PAGE + 128, PAGE + 192, PAGE + 320, PAGE + 448
ITEMS, FIRST, SECOND, A, B, C = (PAGE + i * 128 for i in range(4, 10))


def single(value):
    return struct.pack('<f', value)


class MoveOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, MOVE, 333, '3bf68682a703179bceef27b89f0fbd7cf1c0a07c67bc6030f580dac142ecbb11',
                         FRAME, CALL, 496, '8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e')
        assert self.image[PERIODS - BASE:PERIODS - BASE + 28] == words(*INTERVALS)
        assert self.image[STEP - BASE:STEP - BASE + 4] == single(1)
        assert self.image[GROUPS - BASE:GROUPS - BASE + 8] == bytes(8)

    def observe(self, code, mode, track=None, periods=1):
        caller = track is not None
        e = self.mapped((), code, caller)
        e.mem_map(PAGE, END - PAGE)
        groups = {'none': 0, 'negative': -1, 'two': 2, 'short': 2}.get(mode, 1)
        count = {'empty': 0, 'negative-size': -1, 'single': 1}.get(mode, 2)
        current = {'negative-index': -1, 'wrap': 0x7fffffff}.get(mode, 1)
        e.mem_write(GROUPS, words(0 if mode == 'no-table' else PAGE, groups))
        e.mem_write(PAGE, words(0 if mode == 'bad-group' else GROUP, OTHER))
        e.mem_write(GROUP, words(count, current, 0, COORDS, LAYERS, ITEMS))
        e.mem_write(OTHER, words(0, 17, 3, COORDS, LAYERS, ITEMS))
        e.mem_write(COORDS - 8, words(17, 25, 1, 5, 7, 3))
        e.mem_write(LAYERS - 4, words(-1, 4, 15))
        if mode == 'extreme':
            e.mem_write(COORDS, words(0x7fffffff, 0x80000000, 0x80000000, 0x7fffffff))
            e.mem_write(LAYERS, words(0x80000000, 0x7fffffff))
        e.mem_write(ITEMS, words(0 if mode == 'null-list' else FIRST, SECOND))
        e.mem_write(FIRST, words(A, B, 0))
        e.mem_write(SECOND, words(C, 0))
        if mode == 'no-triangles':
            e.mem_write(FIRST, words(0))
            e.mem_write(SECOND, words(0))
        if mode == 'shared':
            e.mem_write(SECOND, words(A, 0))
        if mode == 'bad-triangle':
            e.mem_write(FIRST, words(END - 40))
        if mode == 'alias':
            e.mem_write(ITEMS, words(A + 40))
            e.mem_write(A + 40, words(A, 0))
        if caller:
            e.mem_write(NOTICES, words(PAGE + 4096))
            e.mem_write(TRACK, words(track))
            initial = INTERVALS[track] * max(1, periods) - (1 if periods else 2)
            e.mem_write(TIMER, single(initial))
        trace = []
        changed = False
        calls = 0

        def access(uc, kind, address, size, value, op):
            nonlocal changed
            if not (PAGE <= address < END or address in (GROUPS, INDEX, TRACK, TIMER, STEP)
                    or PERIODS <= address < PERIODS + 28):
                return
            if op == 'write':
                if mode == 'redirect' and address == A + 40:
                    uc.mem_write(FIRST, words(C))
                    changed = True
                if mode == 'live-count' and address == A + 16:
                    uc.mem_write(GROUP, words(1))
                    changed = True
                if mode == 'redirect-index' and address == GROUP + 8:
                    uc.mem_write(PAGE, words(OTHER))
                    changed = True
                if mode == 'short' and address == GROUP + 4:
                    uc.mem_write(INDEX, words(1))
                    changed = True
            else:
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

        def dispatch(uc, address, size, data):
            nonlocal calls
            trace.append(('move',))
            calls += 1

        entry = FRAME if caller else MOVE if code is None else CANDIDATE
        target = MOVE if code is None else CANDIDATE
        e.hook_add(UC_HOOK_CODE, dispatch, begin=target, end=target)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        faults = execute(e, entry)
        if code is None:
            assert bool(faults) == (mode in ('alias', 'null-list', 'bad-triangle', 'no-table', 'bad-group'))
            assert changed == (mode in ('redirect', 'live-count', 'redirect-index', 'short'))
            if caller:
                assert calls == int(periods > 0)
                assert e.mem_read(TIMER, 4) == single(0 if periods else INTERVALS[track] - 1)
            if mode == 'normal' and calls:
                assert e.mem_read(A + 16, 28) == words(6, -2, 6, -2, 6, -2, 11)
                assert e.mem_read(C + 16, 28) == words(-6, 2, -6, 2, -6, 2, -11)
            if mode == 'redirect':
                assert read_word(e, A + 40) == 11 and read_word(e, A + 16) == 0
            if mode == 'alias':
                assert read_word(e, A + 40) == A + 11 + (6 << 24)
                assert faults[0][1] == read_word(e, A + 40) + 20
            if mode == 'shared':
                assert e.mem_read(A, 44) == bytes(44)
            if mode == 'redirect-index':
                assert read_word(e, GROUP + 4) == 1 and read_word(e, OTHER + 4) == 18
            if mode in ('empty', 'negative-size'):
                assert e.mem_read(GROUP + 4, 8) == words(2, 1)
        return dict(final=dict(faults=faults, calls=calls, memory=digest(e.mem_read(PAGE, END - PAGE)),
                               globals=e.mem_read(GROUPS, 8).hex(), timer=e.mem_read(TIMER, 4).hex()),
                    accesses=trace)

    def compare(self, variants):
        modes = ['normal', 'none', 'negative', 'two', 'short', 'empty', 'negative-size', 'single',
                 'negative-index', 'wrap', 'extreme', 'no-table', 'bad-group', 'null-list', 'no-triangles',
                 'bad-triangle', 'shared', 'alias', 'redirect', 'redirect-index', 'live-count']
        scenarios = [(mode,) for mode in modes]
        scenarios += [('normal', track, periods) for track in range(7) for periods in (0, 1, 3)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in scenarios]
