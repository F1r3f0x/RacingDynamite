"""Signed height scoring of paired spatial objects and mesh triangles."""
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX

from table_init.contract import CANDIDATE, STACK, OriginalImage, digest, execute, row, words

HEIGHT, RAYCAST = 0x413380, 0x412fc0
HEIGHT_SHA = '3b89c5dc55857fc3f0fcbae460a7d14492097ee17be1856a72e7876472663fe4'
RAYCAST_SHA = 'b1549103198ca4392a05ee3dca7a3040e4e2d60c96da1836197dc87198f1fa1d'
PAIR, OBJECT, MESH, TRIANGLE, END = 0x710000, 0x710100, 0x710400, 0x710800, 0x711000


class HeightOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, HEIGHT, 71, HEIGHT_SHA, RAYCAST, 0x4130c7, 958, RAYCAST_SHA)
        self.bindings = {}

    def observe(self, code, mode, ys, translation, x, z):
        pair, obj, mesh, tri = PAIR, OBJECT, MESH, TRIANGLE
        indices = [0, 1, 2]
        if mode == 'bad-pair':
            pair = END - 4
        if mode == 'bad-object':
            obj = END - 4
        if mode == 'bad-translation':
            obj = END - 16
        if mode == 'bad-vertex':
            mesh = END - 24
        if mode == 'bad-triangle':
            tri = END - 12
        if mode == 'repeated':
            indices = [2, 2, 0]
        if mode == 'wrapped':
            indices = [0x40000000, 0x80000001, 0xc0000002]
        args = (pair, x, z)
        e = self.mapped(args, code)
        e.mem_map(PAIR, END - PAIR)
        e.mem_write(pair, words(obj, tri)[:END - pair])
        e.mem_write(obj, words(0x1234, mesh, 56, x, translation, z)[:END - obj])
        e.mem_write(tri, words(0xabcd, *indices)[:END - tri])
        for i, y in enumerate(ys):
            address = mesh + 12 + 12 * i
            if address < END:
                e.mem_write(address, words(y))
        trace = []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))
            if mode == 'cached' and address == mesh + 12:
                uc.mem_write(tri + 8, words(2))
                trace.append(('change-second', 2))
            if mode == 'live' and address == mesh + 24:
                # The last index is still live after fetching two coordinates.
                uc.mem_write(tri + 12, words(0))
                trace.append(('change-index', 0))

        e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=PAIR, end=END - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=PAIR, end=END - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=STACK, end=STACK + 12)
        faults = execute(e, HEIGHT if code is None else CANDIDATE, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            if mode.startswith('bad-'):
                assert len(faults) == 1
            else:
                if mode == 'live':
                    indices[2] = 0
                total = sum(ys[i & 0x3fffffff] for i in indices)
                signed = (total + 2**31) % 2**32 - 2**31
                expected = translation + (abs(signed) // 3) * (-1 if signed >= 0 else 1)
                assert result == expected & 0xffffffff
        return dict(final=dict(result=result, faults=faults, memory=digest(e.mem_read(PAIR, END - PAIR))),
                    accesses=trace)

    def compare(self, variants):
        vectors = ((0, 0, 0), (1, 2, 4), (-11, 6, -3), (-1, 0, 0), (2, 0, 0),
                   (0x7fffffff, 1, 0), (-0x80000000, -1, 0), (0x78000000,) * 3)
        cases = [('score', ys, base, x, z) for ys in vectors
                 for base in (0, 0x7fffffff, -0x80000000) for x, z in ((0, 0), (-7, 19))]
        cases += [(mode, (17, -23, 105), 4, 1, 9)
                  for mode in ('bad-pair', 'bad-object', 'bad-translation', 'bad-vertex', 'bad-triangle',
                               'wrapped', 'repeated', 'live', 'cached')]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
