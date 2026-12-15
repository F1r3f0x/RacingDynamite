"""Compare resource vertex projection and the original CRT conversion."""
from itertools import product
from random import Random
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EDX, UC_X86_REG_FP7,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)

from font_scan.contract import FTOL, locked_conversion
from table_init.contract import CANDIDATE, OriginalImage, digest, execute, read_word, row, words

PROJECT, INSTANCE, CALL = 0x45eea0, 0x45e880, 0x45e9ce
PROJECT_SHA = 'e2898e291ebb52536747c55f467f00b4c64fd06d31629e64a2d77b11a11e88f8'
INSTANCE_SHA = 'b65ccdddf912cd0018f1102477f0faf60c5b64c3f0634b9b54f9e47b18b16384'
CURSOR = 0x5203c8
ARENA, END = 0x760000, 0x761000
MESH, LENS, MATRIX, XYZ, OUT = (ARENA + i for i in (0x100, 0x200, 0x300, 0x400, 0x500))
DEFAULT_POINTS = (4., 3., 8., 11., -2., 7., -23., 24.75, .125)
DEFAULT_MATRIX = (1.5, -.25, .03125, 0., 1., 0., -2., .5, 1.)


def floats(*items):
    return struct.pack('<' + 'f' * len(items), *items)


class Oracle(OriginalImage):
    targets = {'__ftol': FTOL}
    data_targets = {'_g_resourceDrawNodeCursor': CURSOR}

    def __init__(self, root):
        super().__init__(root, PROJECT, 243, PROJECT_SHA, INSTANCE, CALL, 412, INSTANCE_SHA)
        self.runtime = locked_conversion(root, self.image)

    def capture(self, code, case):
        mesh = case.get('mesh', MESH)
        lens = case.get('lens', LENS)
        matrix = case.get('matrix', MATRIX)
        xyz = case.get('xyz', XYZ)
        points = case.get('points', DEFAULT_POINTS)
        count = case.get('count', len(points) // 3)
        shift = case.get('shift', (0.5, -1.5, 2.25))
        control = case.get('cw', 0x37f)
        args = (mesh, lens, matrix, 0x7a0010, *struct.unpack('<3I', floats(*shift)))
        e = self.mapped(args, code)
        e.mem_map(ARENA, END - ARENA)
        e.mem_write(ARENA, bytes(range(256)) * 16)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        if case.get('incoming'):
            e.reg_write(UC_X86_REG_FPSW, 7 << 11)
            e.reg_write(UC_X86_REG_FPTAG, 0x3fff)
            e.reg_write(UC_X86_REG_FP7, (0xa000000000000000, 0x3fff))
        cursor = case.get('cursor', OUT)
        e.mem_write(CURSOR, words(cursor))
        if ARENA <= mesh < END:
            e.mem_write(mesh, words(count, xyz)[:END - mesh])
        if ARENA <= lens < END:
            projection = bytes(40) + floats(*case.get('scales', (123.5, 914.5))) + words(*case.get('centers', (100, -200))) + bytes(4)
            e.mem_write(lens, projection[:END - lens])
        if ARENA <= matrix < END:
            e.mem_write(matrix, floats(*case.get('rotation', DEFAULT_MATRIX))[:END - matrix])
        if ARENA <= xyz < END:
            e.mem_write(xyz, floats(*points)[:END - xyz])
        trace, conversions = [], []

        def access(uc, _kind, address, width, value, op):
            value = int.from_bytes(uc.mem_read(address, width), 'little') if op == 'read' else value & 0xffffffff
            trace.append((op, address, width, value))

        def converted(uc, _address, _width, _data):
            event = ('convert', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX))
            conversions.append(event)
            trace.append(event)

        for start, end in ((ARENA, END - 1), (CURSOR, CURSOR + 3)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)
        e.hook_add(UC_HOOK_CODE, converted, begin=FTOL + 38, end=FTOL + 38)
        faults = execute(e, PROJECT if code is None else CANDIDATE, args)
        assert e.reg_read(UC_X86_REG_FPCW) == control
        return dict(final=dict(faults=faults, conversions=conversions, arena=digest(e.mem_read(ARENA, END - ARENA)),
                               cursor=read_word(e, CURSOR), depth=e.reg_read(UC_X86_REG_FPSW) & 0x3800 if not faults else None,
                               exceptions=e.reg_read(UC_X86_REG_FPSW) & 0x3f if not faults else None,
                               incoming=e.reg_read(UC_X86_REG_FP7) if case.get('incoming') else None),
                    accesses=trace)

    def compare(self, bodies):
        cases = [{}, {'count': 0}, {'count': -8}, {'count': 1}, {'incoming': True},
                 {'lens': 0}, {'lens': END - 52}, {'mesh': END - 4}, {'mesh': 0},
                 {'matrix': END - 24}, {'matrix': 0}, {'xyz': END - 8}, {'xyz': 0}, {'count': 0,'xyz': 0},
                 {'cursor': END}, {'cursor': END - 4}, {'cursor': END - 8},
                 {'cursor': XYZ + 12}, {'cursor': XYZ + 4}, {'cursor': LENS + 40},
                 {'cursor': MATRIX + 4}, {'centers': (0x7ffffff0, 0xffffff00)},
                 {'cursor': CURSOR, 'centers': (OUT, 10), 'scales': (0., 0.)}]
        point_sets = (DEFAULT_POINTS, (0., 0., 0.), (1e34, 2., -1e33),
                      (float('nan'), float('inf'), 3.), (-0., -0., -0.),
                      (1e-44, -1e-44, 1e-44), (1e7, -1e10, 1e9))
        cases += [dict(points=points, shift=(0., 0., 0.), cw=0x7f | precision | mode)
                  for points, precision, mode in product(point_sets, (0, 0x200, 0x300), (0, 0x400, 0x800, 0xc00))]
        rng = Random(PROJECT)
        for i in range(40):
            matrix = tuple(rng.uniform(-8, 8) for _ in range(9))
            points = tuple(rng.uniform(-4096, 4096) for _ in range(12))
            cases.append(dict(points=points, rotation=matrix, cw=0x37f | ((i & 3) << 10)))
        return [row(str(case), self.capture(None, case), {name: self.capture(body, case) for name, body in bodies.items()})
                for case in cases]
