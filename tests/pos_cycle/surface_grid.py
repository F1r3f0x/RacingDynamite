"""Observe publication and in-place relocation of the stage-three SRF grid."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

GRID, LOAD, BUFFER = 0x412670, 0x4574a0, 0x4937bc
A, NODES, ROWS, WIDTH, CW, B, CH, COLS, HEIGHT, CELLS = (
    0x4c53a4, 0x4c53a8, 0x4c53b0, 0x4c53b4, 0x4c53b8, 0x4c53c0, 0x4c53c8, 0x4c53cc, 0x4c53d0, 0x4c53d4)
NAME, RAW, END = 0x700000, 0x700100, 0x701000


class SurfaceGrid(OriginalImage):
    def __init__(self, root):
        super().__init__(root, GRID, 302, '7dbd6f1f07db467b8987bcddeb596fa70b97c85673bd20861ae6e7b553f151db',
                         0x418c40, 0x418ce6, 386, '62bda8d486aa464ff4e2fe36eaf1f21036acfe9c9fd3298d56d5aea6ed7e9320')
        self.targets = dict(_File_LoadToMemory=LOAD)
        self.bindings = dict(_g_menuSpatialGridBuffer=BUFFER, _g_menuSpatialGridWidth=WIDTH,
                             _g_menuSpatialGridHeight=HEIGHT, _g_menuSpatialGridCellH=CH,
                             _g_menuSpatialGridCellW=CW, _g_menuSpatialGridCols=COLS,
                             _g_menuSpatialGridRows=ROWS, _g_menuSpatialGridCells=CELLS,
                             _g_menuSpatialGridNodes=NODES, _g_menuSpatialGridPtrsA=A, _g_menuSpatialGridPtrsB=B)

    def observe(self, code, mode, cols, rows, nodes, a, b, base):
        args = (NAME, base)
        e = self.mapped(args, code)
        e.mem_map(NAME, END-NAME)
        e.mem_write(NAME, b'LEVELS\\CANADA\\CANADA.SRF\0')
        raw = dict(null=0, unaligned=RAW+3, header=END-28, cell=END-40,
                   node=END-56, pointer=END-64, overlap=ROWS).get(mode, RAW)
        for addr in self.bindings.values():
            e.mem_write(addr, words(0x12345678))
        if raw:
            data = words(800, 600, 300, 200, cols, rows, nodes, a, b,
                         *((0x7ffffffe+i*0x80123457) for i in range(512)))
            e.mem_write(raw, data[:max(0, END-raw)] if raw >= RAW else data[:128])
        events = []

        def load(uc, pc, size, data):
            filename = read_word(uc, uc.reg_read(UC_X86_REG_ESP)+4)
            events.append(('call', filename, raw))
            uc.reg_write(UC_X86_REG_EAX, raw)
            uc.reg_write(UC_X86_REG_ECX, 0xcccccccc)
            uc.reg_write(UC_X86_REG_EDX, 0xdddddddd)

        def access(uc, kind, addr, size, value, op):
            assert size == 4
            if op == 'r':
                value = read_word(uc, addr)
            elif mode == 'shrink' and addr == RAW+40:
                uc.mem_write(ROWS, words(0))
            elif mode == 'redirect' and addr == RAW+36:
                uc.mem_write(CELLS, words(RAW+500))
                uc.mem_write(A, words(RAW+1024))
            elif mode == 'rebase' and addr == RAW+80:
                uc.mem_write(NODES, words(RAW+700))
            events.append((op, addr, value & 0xffffffff))

        e.mem_write(LOAD, b'\xc3')
        e.hook_add(UC_HOOK_CODE, load, begin=LOAD, end=LOAD)
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=BASE, end=END-1)
        faults = execute(e, GRID if code is None else CANDIDATE, args)
        result = e.reg_read(UC_X86_REG_EAX) if not faults else None
        if code is None:
            assert events[:2] == [('call', NAME, raw), ('w', BUFFER, raw)]
            if mode in ('null', 'header', 'cell', 'node', 'pointer'):
                assert len(faults) == 1
            if not faults:
                assert result == 1
            if mode == 'normal' and cols == 2 and rows == 1:
                assert read_word(e, NODES) == raw+60
                assert read_word(e, RAW+80) == (0x7ffffffe+11*0x80123457+base) & 0xffffffff
        return dict(final=dict(faults=faults, result=result, globals=digest(e.mem_read(A-16, 256)),
                               buffer=read_word(e, BUFFER), storage=digest(e.mem_read(NAME, END-NAME))),
                    accesses=events)

    def compare(self, variants):
        cases = [('normal', *header, base) for header in (
            (2, 1, 2, 1, 2), (4, 4, 29, 17, 9), (0, 0, 0, 0, 0), (0, 0, 3, 0, 2),
            (-1, 2, -1, -1, -1), (65536, 65536, 1, 0x7fffffff, 1), (-1, -1, 1, 1, 1))
            for base in (0, 42, 0x7fffffff, 0xffffffff)]
        cases.extend((mode, 2, 1, 2, 1, 2, -1) for mode in
                     ('unaligned', 'null', 'header', 'cell', 'shrink', 'redirect', 'rebase', 'overlap'))
        cases.extend([(mode, 0, 0, 1, 1, 2, 5) for mode in ('node', 'pointer')])
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
