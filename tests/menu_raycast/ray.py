"""End-to-end surface queries, including candidate collection and scoring."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_ESP)

from port_leaf_contract import bind_body
from table_init.contract import CANDIDATE, STOP, OriginalImage, digest, execute, read_word, row, words

RAY, CHECKPOINT = 0x412fc0, 0x429a40
RAY_SHA = 'b1549103198ca4392a05ee3dca7a3040e4e2d60c96da1836197dc87198f1fa1d'
CHECKPOINT_SHA = '4f771d8f3ee828e2dc2b6db70c9a755179b08fb1e0dd7d9fede27d0ec8eccd90'
WIDTH, HEIGHT, COLS, GRID = 0x4c53b8, 0x4c53c8, 0x4c53cc, 0x4c53d4
LIMIT, RESULT, SCRATCH, PAIRS = 0x4c53d8, 0x4c53e0, 0x4c542c, 0x63a170
CELL, TABLE, ROW, OBJECT, MESH, END = 0x710000, 0x710100, 0x710200, 0x710300, 0x710500, 0x711000
CHILDREN = ('_Menu_TestSpatialPositiveDZ', '_Menu_TestSpatialNegativeDZ', '_Menu_ComputeSpatialTriangleHeight')


class RayOracle(OriginalImage):
    def __init__(self, root, menu):
        super().__init__(root, RAY, 958, RAY_SHA, CHECKPOINT, 0x42a362, 3718, CHECKPOINT_SHA)
        self.bindings = dict(_g_menuSpatialGridCellW=WIDTH, _g_menuSpatialGridCellH=HEIGHT,
                             _g_menuSpatialGridCols=COLS, _g_menuSpatialGridCells=GRID,
                             _g_menuSpatialRayEnd=LIMIT, _g_menuSpatialRayResult=RESULT,
                             _g_menuSpatialRayScratch=SCRATCH, _g_menuSpatialRayCandidates=PAIRS)
        self.targets = dict(zip(CHILDREN, (0x760000, 0x760400, 0x760800)))
        self.bodies = {address: bind_body(menu.function(name), address, {}, {})
                       for name, address in self.targets.items()}

    def observe(self, code, mode, y=3, first=7, second=8):
        x, z = (-31, -1) if mode == 'negative' else (37, 35) if mode == 'offset' else (0, 0)
        if mode == 'overflow-x':
            x = -2**31
        if mode == 'overflow-z':
            z = -2**31
        args = (x, y, z)
        e = self.mapped(args, code)
        e.mem_map(CELL, END - CELL)
        if code is not None:
            e.mem_map(0x760000, 4096)
            for address, body in self.bodies.items():
                assert len(body) < 1024
                e.mem_write(address, body)
        e.mem_write(WIDTH, words(0 if mode == 'zero-x' else -1 if mode == 'overflow-x' else 32))
        e.mem_write(HEIGHT, words(0 if mode == 'zero-z' else -1 if mode == 'overflow-z' else 32, 2))
        e.mem_write(GRID, words(CELL - 36 if mode == 'offset' else CELL))
        e.mem_write(LIMIT, b'\xcc' * (SCRATCH + 88 - LIMIT))
        e.mem_write(PAIRS, b'\xdd' * 64)
        positive = mode != 'miss'
        negative = mode not in ('miss', 'single')
        e.mem_write(CELL, words(TABLE, TABLE + 8, 65536 * positive + negative))
        e.mem_write(TABLE, words(ROW, END, ROW + 24, END))
        for i, kind in enumerate((first, second)):
            mesh, obj = MESH + i * 128, OBJECT + i * 64
            e.mem_write(ROW + i * 24, words(x, z, 0, 0, (11 << 16) | (0xfffc if i else 4), obj))
            e.mem_write(obj, words(obj, mesh, 0, 44, 0, 55))
            e.mem_write(obj + 30, struct.pack('<hh', -35, -81))
            v = -3 if i else -9
            if mode == 'equal':
                v = -9
            if mode == 'wrapped':
                v = 0x7fffffff - i
            e.mem_write(mesh, words(3, 1, 0, v, 0, 4, v, 0, 0, v, 4, kind << 16, 0, 1, 2))
        if mode == 'third':
            # A second positive row followed by the winning negative row.
            e.mem_write(CELL, words(TABLE, TABLE + 8, 0x20001))
            e.mem_write(TABLE + 4, words(ROW))
        if mode == 'wrapped':
            e.mem_write(MESH + 8, words(-0x80000000, 0x7fffffff, 0x7fffffff))
            e.mem_write(OBJECT + 12, words(-100, -2, 541))
        if mode == 'bad-coordinate':
            e.mem_write(MESH + 48, words(0x1000))
        if mode == 'bad-triangle':
            e.mem_write(ROW + 18, b'\xff\xff')
        trace = []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))

        def child(uc, pc, size, index):
            sp = uc.reg_read(UC_X86_REG_ESP)
            if index == 2:
                trace.append(('score', *struct.unpack('<Iii', uc.mem_read(sp + 4, 12))))
                return
            if code is None:
                inputs = [uc.reg_read(reg) for reg in (UC_X86_REG_ESI, UC_X86_REG_ECX, UC_X86_REG_EDX,
                                                       UC_X86_REG_EBX, UC_X86_REG_EDI)]
            else:
                inputs = struct.unpack('<5I', uc.mem_read(sp + 4, 20))
            trace.append(('scan', index, *inputs))

        for i, pc in enumerate((0x446578, 0x4465e1, 0x413380) if code is None else self.bodies):
            e.hook_add(UC_HOOK_CODE, child, i, begin=pc, end=pc)
        for start, end in ((WIDTH, SCRATCH + 87), (PAIRS, PAIRS + 63), (CELL, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=start, end=end)
        entry = RAY if code is None else CANDIDATE
        if mode.startswith(('zero-', 'overflow-')):
            faults = []

            def interrupt(uc, number, opaque):
                faults.append(number)
                uc.emu_stop()

            e.hook_add(UC_HOOK_INTR, interrupt)
            e.emu_start(entry, STOP, count=10000)
            assert faults == [0]
        else:
            faults = execute(e, entry, args)
        result = e.reg_read(UC_X86_REG_EAX) if not faults else None
        if code is None:
            if mode.startswith(('bad-', 'zero-', 'overflow-')):
                assert len(faults) == 1
            else:
                assert result == RESULT
                if mode == 'pair':
                    def score(height):
                        distance = (height - y + 2**31) % 2**32 - 2**31
                        cost = -distance if distance < 0 else distance * distance
                        return (cost + 2**31) % 2**32 - 2**31

                    low1, low2 = 40 <= first <= 79, 40 <= second <= 79
                    choose2 = (low1 and not low2) or (low1 == low2 and score(3) < score(9))
                    assert read_word(e, RESULT + 52) == OBJECT + 64 * choose2
                if mode == 'third':
                    assert read_word(e, LIMIT) == PAIRS + 24
                    assert read_word(e, SCRATCH) == PAIRS + 16
                if mode == 'sentinel':
                    assert read_word(e, SCRATCH) == PAIRS
                    assert 10**9 < (3 - y)**2 < (9 - y)**2 < 2**31
                if mode == 'miss':
                    assert e.mem_read(RESULT, 64) == words(-1) + b'\xcc' * 60
                if mode == 'single':
                    assert e.mem_read(RESULT, 16) == words(7, 0, 16, 0)
                    assert e.mem_read(RESULT + 52, 12) == words(OBJECT, -81, -35)
        return dict(final=dict(result=result, faults=faults, pairs=bytes(e.mem_read(PAIRS, 64)).hex(),
                               state=bytes(e.mem_read(LIMIT, SCRATCH + 88 - LIMIT)).hex(),
                               memory=digest(e.mem_read(CELL, END - CELL))), accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('single', 'miss', 'negative', 'offset', 'equal', 'wrapped', 'bad-coordinate', 'bad-triangle', 'zero-x', 'zero-z', 'overflow-x', 'overflow-z')]
        cases += [('third',), ('sentinel', -32000, 40, 79)]
        cases += [('pair', y, a, b) for y in (-99, 3, 5, 7, 9, 50000, -2**31, 2**31 - 1)
                  for a, b in ((7, 8), (40, 79), (39, 40), (80, 79), (40, 80), (-2, 9))]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
