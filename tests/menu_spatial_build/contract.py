"""Compare allocation, root traversal and live cell scheduling at the builder ABI."""
from unicorn import UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import CANDIDATE, MALLOC, OriginalImage, execute, read_word, row, words

BUILD, REGISTER, POPULATE = 0x4129d0, 0x412d30, 0x412b50
PTRS_A, NODES, NODE_CUR, ROWS, WIDTH, CELL_W, A_CUR = range(0x4c53a4, 0x4c53c0, 4)
PTRS_B, B_CUR, CELL_H, COLS, HEIGHT, CELLS = range(0x4c53c0, 0x4c53d8, 4)
GLOBALS = tuple(range(PTRS_A, CELLS + 4, 4))
ROOTS, ROOT_A, ROOT_B, GUARD = 0x710000, 0x710040, 0x710080, 0x711000
CELL_BUFFER, NODE_BUFFER, TABLE_A, TABLE_B, REDIRECT = range(0x712000, 0x717000, 4096)
ORDINARY = (2, 2, 16, 16, 16)


class DivideFault(Exception):
    pass


class BuildOracle(OriginalImage):
    targets = {'_malloc': MALLOC, '_Menu_RegisterSpatialTreeNodes': REGISTER,
               '_Menu_PopulateSpatialGridCell': POPULATE}
    bindings = dict(zip(('_g_menuSpatialGrid' + suffix for suffix in (
        'PtrsA', 'Nodes', 'NodesCur', 'Rows', 'Width', 'CellW', 'PtrsACur', 'PtrsB',
        'PtrsBCur', 'CellH', 'Cols', 'Height', 'Cells')), GLOBALS))

    def __init__(self, root):
        # Authenticate the builder and its outgoing native cell call. The
        # original image has no located direct caller to the builder itself.
        super().__init__(root, POPULATE, 477, '2b6ea933d59ff0c297a3073c8ee3a9be91d38ae1cf770d3d7d940164eadc8039',
                         BUILD, 0x412b20, 373, '07dd45259b96a5746e89e829d50b75c63f941497fa887571212cf20c05986a4d')

    def observe(self, code, mode, dimensions, fail=0):
        roots = GUARD - 4 if mode == 'root-fault' else ROOTS
        args = (roots, *dimensions)
        e = self.mapped(args, code)
        e.mem_map(ROOTS, 4096)
        e.mem_write(ROOTS, words(ROOT_A, 0, ROOT_B, ROOT_A))
        e.mem_write(GUARD - 4, words(ROOT_A))
        e.mem_write(PTRS_A, words(*(0x55aa0000 + i for i in range(len(GLOBALS)))))
        trace, allocations, registrations, cells = [], [], [], []

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = read_word(uc, address)
            trace.append((op, address, size, value & 0xffffffff))

        def stub(uc, address, size, count):
            stack = uc.reg_read(UC_X86_REG_ESP)
            params = tuple(read_word(uc, stack + 4 + 4 * i) for i in range(count))
            trace.append(('call', address, params))
            if address == MALLOC:
                allocations.append(params[0])
                number = len(allocations)
                buffers = (CELL_BUFFER, NODE_BUFFER, TABLE_A, TABLE_B)
                uc.reg_write(UC_X86_REG_EAX, 0 if number == fail else buffers[number - 1])
            elif address == REGISTER:
                registrations.extend(params)
                uc.mem_write(NODE_CUR, words(read_word(uc, NODE_CUR) + 24))
                if mode == 'live' and len(registrations) == 1:
                    uc.mem_write(ROOTS + 4, words(ROOT_B))
            else:
                cells.append(params)
                if mode == 'live' and len(cells) == 1:
                    for field, value in ((ROWS, 2), (COLS, 2), (CELL_W, 23), (CELL_H, 29), (CELLS, REDIRECT)):
                        uc.mem_write(field, words(value))

        def interrupt(uc, number, _):
            assert number == 0
            uc.emu_stop()
            raise DivideFault

        for addr in self.targets.values():
            e.mem_write(addr, b'\xc3')
            e.hook_add(UC_HOOK_CODE, stub, 3 if addr == POPULATE else 1, begin=addr, end=addr)
        for lo, hi in ((PTRS_A, CELLS + 3), (ROOTS, GUARD - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=lo, end=hi)
        e.hook_add(UC_HOOK_INTR, interrupt)
        try:
            faults = execute(e, BUILD if code is None else CANDIDATE, args)
        except DivideFault:
            faults = [('divide-error',)]
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            if mode == 'root-fault':
                assert len(faults) == 1 and faults[0][1:] == (GUARD, 4)
                assert registrations == [ROOT_A] and allocations == [108, 0x249f00]
            elif mode.startswith('divide-'):
                assert faults == [('divide-error',)] and not allocations
                writes = [event[1] for event in trace if event[0] == 'write']
                assert writes == [WIDTH, HEIGHT, CELL_W, CELL_H] + ([COLS] if mode.endswith('-row') else [])
            else:
                assert not faults and result == (0 if fail else 1)
            if mode == 'ordinary':
                assert allocations == [108, 0x249f00, 0x124f80, 0x124f80][:fail or 4]
                assert registrations == ([ROOT_A, ROOT_B, ROOT_A] if not fail or fail >= 3 else [])
                assert cells == ([] if fail else [(CELL_BUFFER + 12 * (z * 3 + x), 16 * x, 16 * z)
                                                  for z in range(3) for x in range(3)])
            if mode == 'live':
                assert registrations == [ROOT_A, ROOT_B, ROOT_B, ROOT_A]
                assert cells == [(CELL_BUFFER, 0, 0), (REDIRECT + 12, 23, 0),
                                 (REDIRECT + 24, 0, 29), (REDIRECT + 36, 23, 29)]
            if mode == 'negative-rows':
                assert not registrations and not cells and allocations[0] == 0xffffffd0
            if mode == 'zero-cols':
                assert not registrations and not cells and allocations[0] == 0
            if mode == 'wrapped-products':
                assert not registrations and len(cells) == 1 and allocations[0] == 12
            if mode == 'negative-dividend':
                assert not registrations and len(cells) == 2 and allocations[0] == 24
            if mode == 'wrapped-increment':
                assert not registrations and not cells and allocations[0] == 0
        return dict(final=dict(result=result, faults=faults, allocations=allocations, registrations=registrations,
                               cells=cells, globals=[read_word(e, address) for address in GLOBALS]), accesses=trace)

    def compare(self, variants):
        cases = [(f'allocate-failure-{fail}' if fail else 'ordinary', 'ordinary', ORDINARY, fail)
                 for fail in range(5)]
        cases += [(mode, mode, dimensions, 0) for mode, dimensions in (
            ('live', ORDINARY), ('root-fault', ORDINARY), ('negative-rows', (1, -3, 16, 16, 16)),
            ('zero-cols', (-1, 2, 16, 16, 16)), ('wrapped-products', (65536, 65536, 65536, 1, 1)),
            ('negative-dividend', (-1, 1, 15, 16, 15)), ('wrapped-increment', (0x7fffffff, 0, 1, 1, 1)),
            ('divide-zero-col', (1, 2, 16, 0, 16)), ('divide-zero-row', (1, 2, 16, 16, 0)),
            ('divide-overflow-col', (-0x80000000, 2, 1, -1, 16)),
            ('divide-overflow-row', (1, -0x80000000, 1, 16, -1)),
        )]
        return [row(label, self.observe(None, mode, dims, fail),
                    {name: self.observe(body, mode, dims, fail) for name, body in variants.items()})
                for label, mode, dims, fail in cases]
