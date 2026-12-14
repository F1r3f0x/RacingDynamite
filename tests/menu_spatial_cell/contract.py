"""Ordered spatial grid cell tests and forward/reverse pointer lists."""
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE

from table_init.contract import CANDIDATE, OriginalImage, digest, execute, read_word, row, words

POPULATE, BUILD = 0x412b50, 0x4129d0
POPULATE_SHA = '2b6ea933d59ff0c297a3073c8ee3a9be91d38ae1cf770d3d7d940164eadc8039'
BUILD_SHA = '07dd45259b96a5746e89e829d50b75c63f941497fa887571212cf20c05986a4d'
NODES, LIMIT, WIDTH, REVERSE, FORWARD, HEIGHT = 0x4c53a8, 0x4c53ac, 0x4c53b8, 0x4c53bc, 0x4c53c4, 0x4c53c8
CELL, ROWS, A, B, END = 0x710000, 0x710200, 0x710400, 0x710600, 0x711000


class CellOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, POPULATE, 477, POPULATE_SHA, BUILD, 0x412b20, 373, BUILD_SHA)
        self.bindings = dict(_g_menuSpatialGridNodes=NODES, _g_menuSpatialGridNodesCur=LIMIT,
                             _g_menuSpatialGridCellW=WIDTH, _g_menuSpatialGridCellH=HEIGHT,
                             _g_menuSpatialGridPtrsACur=REVERSE, _g_menuSpatialGridPtrsBCur=FORWARD)

    def observe(self, code, mode, origin=1, span=3, left=0, right=0, x=0):
        args = (END - 10 if mode == 'bad-cell' else CELL, x, 0)
        e = self.mapped(args, code)
        e.mem_map(CELL, END - CELL)
        e.mem_write(CELL, b'\xcc' * 4096)
        count = {'empty': 0, 'mixed': 4, 'shorten': 3, 'bad-row': 2}.get(mode, 1)
        rows = END - 24 if mode == 'bad-row' else ROWS
        e.mem_write(NODES, words(rows, rows + 24 * count))
        e.mem_write(WIDTH, words(8, END if mode == 'bad-reverse' else A))
        e.mem_write(FORWARD, words(END if mode == 'bad-forward' else B, 8))
        e.mem_write(rows, words(4, origin, left, right, (span & 65535) | 0x4000000, 0))
        for i in range(1, 4):
            e.mem_write(ROWS + i * 24, words(4, 3, 0, 0, (0, 0xfffd, 2)[i - 1], 0))
        trace = []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))
            if op == 'w' and address == B:
                if mode == 'shorten':
                    uc.mem_write(LIMIT, words(ROWS + 24))
                if mode == 'redirect':
                    uc.mem_write(FORWARD, words(B + 80))
            if mode == 'rollover' and op == 'r' and address == ROWS + 16:
                uc.mem_write(CELL + 10, b'\xff\xff')

        for lo, hi in ((NODES, HEIGHT + 3), (CELL, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=lo, end=hi)
        faults = execute(e, POPULATE if code is None else CANDIDATE, args)
        if code is None:
            if mode.startswith('bad-'):
                assert len(faults) == 1
            else:
                assert not faults
            if mode == 'mixed':
                assert e.mem_read(CELL, 12) == words(B, A, 0x20002)
                assert e.mem_read(A, 8) == words(ROWS + 24, ROWS + 48)
                assert e.mem_read(B, 8) == words(ROWS, ROWS + 72)
            if mode == 'bad-forward':
                assert e.mem_read(CELL, 12) == words(END, 0, 0x10000)
            if mode == 'redirect':
                assert read_word(e, FORWARD) == B + 84
            if mode == 'rollover':
                assert e.mem_read(CELL, 12) == words(0, 0, 0) and read_word(e, B) == ROWS
            if mode == 'signed-delta':
                assert e.mem_read(CELL, 12) == words(B, 0, 0x10000)
        return dict(final=dict(memory=digest(e.mem_read(CELL, END - CELL)), faults=faults,
                               globals=bytes(e.mem_read(NODES, HEIGHT + 4 - NODES)).hex()), accesses=trace)

    def compare(self, variants):
        cases = [('edges', origin, span, left, right, x)
                 for origin, span in ((-3, 8), (0, 1), (8, 4), (9, 32767), (0, 0),
                                      (3, -7), (8, -8), (11, -6), (0x7fffffff, 1))
                 for left, right in ((-65536, 32768), (65536, -65536), (0, 0), (0x7fffffff, -12345))
                 for x in (-10, 0, 8, 0x7fffffff)]
        cases += [(mode,) for mode in ('mixed', 'empty', 'bad-cell', 'bad-row', 'bad-forward',
                                       'shorten', 'redirect', 'rollover')]
        cases += [('bad-reverse', 4, -3), ('signed-delta', -3, 8, 65536, 65536, -6)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
