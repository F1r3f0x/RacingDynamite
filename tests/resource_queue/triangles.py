"""Observe triangle culling, queue insertion, and ordered UV publication."""
from itertools import product
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_READ
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)

from font_scan.contract import FTOL, locked_conversion
from table_init.contract import CANDIDATE, OriginalImage, digest, execute, read_word, row, words

QUEUE, INSTANCE, CALL = 0x45f030, 0x45e880, 0x45e9ef
QUEUE_SHA = '4baa7bd1a6a6712e96266e6d528d8108d270409edc4b81b01b559f6c866409f8'
INSTANCE_SHA = 'b65ccdddf912cd0018f1102477f0faf60c5b64c3f0634b9b54f9e47b18b16384'
COPY, FREE, SPRITE = 0x460cf0, 0x4611b0, 0x4612e0
PACKETS, COUNT, CURSOR, BUCKETS, STATE, SCALE = 0x51fd18, 0x51fe44, 0x51fe28, 0x51feac, 0x520390, 0x47af04
AREA, END = 0x760000, 0x762000
MESH, POINTS, FACES, ALT_FACES, MATERIALS, PARAMETERS, UV, ALT_UV, SURFACE, SENTINEL = (
    0x760080, 0x760100, 0x760200, 0x760300, 0x760400, 0x760500, 0x760600, 0x760700, 0x760800, 0x761f00)
TARGETS = dict(_Gfx_CopyNamedPrimitiveDescriptor=COPY, _Gfx_FreeNamedPrimitiveDescriptor=FREE,
               _Gfx_CopySpriteDescriptor=SPRITE, __ftol=FTOL)
DATA = dict(_g_resourceDrawPacketWords=PACKETS, _g_resourceDrawCount=COUNT,
            _g_resourceDrawVertexCursor=CURSOR, _g_resourceDrawBuckets=BUCKETS,
            _g_resourceDrawState=STATE, _g_resourceUvScale=SCALE)
DEFAULT_POINTS = (8, 80, 128, 16, 16, 256, 64, 24, 384, 16, -24, 512)
DEFAULT_UV = (.5, 1.25, -2.125, .125, 0., -3.125)


class Oracle(OriginalImage):
    targets = TARGETS
    data_targets = DATA

    def __init__(self, root):
        super().__init__(root, QUEUE, 853, QUEUE_SHA, INSTANCE, CALL, 412, INSTANCE_SHA)
        self.runtime = locked_conversion(root, self.image)
        assert self.image[SCALE - 0x400000:SCALE - 0x400000 + 4] == struct.pack('<f', 256.0)

    def capture(self, code, case):
        mesh = case.get('mesh', MESH)
        points = case.get('points_root', POINTS)
        args = (mesh, 0x7a0000, 0x7a0004, points)
        e = self.mapped(args, code)
        e.mem_map(AREA, END - AREA)
        e.mem_write(AREA, bytes(range(256)) * 32)
        e.mem_write(SENTINEL, words(0, 0))
        e.mem_write(BUCKETS, words(*([SENTINEL] * 1024)))
        e.mem_write(COUNT, words(case.get('packet', 0)))
        e.mem_write(STATE, words(case.get('state', 0)))
        e.mem_write(CURSOR, words(case.get('cursor', SURFACE)))
        if AREA <= mesh < END:
            e.mem_write(mesh, words(4, points, 0, case.get('count', 1), case.get('faces_root', FACES),
                                    case.get('uv_root', UV), 0, case.get('materials_root', MATERIALS), 0))
        if AREA <= points < END:
            e.mem_write(points, words(*case.get('points', DEFAULT_POINTS)))
        e.mem_write(FACES, words(3, *case.get('order', (0, 2, 1)), 3, 0, 2, 3, 3, 0, 2, 1))
        e.mem_write(ALT_FACES, words(3, 0, 2, 3, 3, 0, 2, 1))
        params = case.get('params', PARAMETERS)
        e.mem_write(PARAMETERS, words(12, case.get('flag', 1), 51, 0))
        e.mem_write(MATERIALS, words(4, 8, 99))
        texture = case.get('texture', DEFAULT_UV)
        e.mem_write(UV, struct.pack('<18f', *texture, *reversed(texture), *texture))
        e.mem_write(ALT_UV, struct.pack('<18f', *(4 + v for v in (*texture, *texture, *texture))))
        if case.get('readonly'):
            e.mem_protect(END - 4096, 4096, UC_PROT_READ)
        control = case.get('cw', 0x37f)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        trace, calls = [], []

        def service(uc, pc, _width, _data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            ptr = read_word(uc, sp + 4)
            if pc == COPY:
                event = ('copy', read_word(uc, sp + 8))
                uc.mem_write(ptr, bytes(33) + words(params) + bytes(40))
                if case.get('redirect_face'):
                    uc.mem_write(MESH + 16, words(ALT_FACES))
            elif pc == SPRITE:
                event = ('sprite', read_word(uc, sp + 8))
                width, height = case.get('size', (64, 48))
                uc.mem_write(ptr, words(0, width, height, 0, 0x90807654, *([0] * 11)))
                if case.get('redirect_uv'):
                    uc.mem_write(MESH + 20, words(ALT_UV))
                    uc.mem_write(CURSOR, words(SURFACE + 128))
            else:
                event = ('free', read_word(uc, ptr + 33))
            calls.append(event)
            trace.append(event)
            uc.reg_write(UC_X86_REG_EAX, 0xaabb1234)
            uc.reg_write(UC_X86_REG_ECX, 0x45e01234)
            uc.reg_write(UC_X86_REG_EDX, 0x74123456)

        def access(uc, _kind, address, width, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, width), 'little')
            trace.append((op, address, width, value & ((1 << (8 * width)) - 1)))

        def converted(uc, _pc, _width, _data):
            trace.append(('convert', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))

        for address in (COPY, FREE, SPRITE):
            e.mem_write(address, b'\xc3')
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        e.hook_add(UC_HOOK_CODE, converted, begin=FTOL + 38, end=FTOL + 38)
        regions = ((AREA, END - AREA), (CURSOR, BUCKETS + 4096 - CURSOR), (SCALE, 4))
        for start, extent in regions:
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=start + extent - 1)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=start + extent - 1)
        faults = execute(e, QUEUE if code is None else CANDIDATE, args)
        assert e.reg_read(UC_X86_REG_FPCW) == control
        if not case and code is None:
            assert calls == [('copy', 4), ('sprite', 51), ('free', PARAMETERS)]
            assert not faults and read_word(e, CURSOR) == SURFACE + 32
            assert read_word(e, BUCKETS + 6 * 4) == BUCKETS + 17 * 4
            assert read_word(e, COUNT) == 4 and read_word(e, STATE) == 1
        return dict(final=dict(faults=faults, calls=calls,
                               state=[digest(e.mem_read(start, size)) for start, size in regions],
                               exceptions=e.reg_read(UC_X86_REG_FPSW) & 0x3f if not faults else None,
                               depth=e.reg_read(UC_X86_REG_FPSW) & 0x3800 if not faults else None),
                    accesses=trace)

    def compare(self, bodies):
        cases = [{}, {'count': 0}, {'count': -1}, {'count': 3}, {'order': (0, 1, 2)},
                 {'order': (0, 0, 0)}, {'order': (0, 1, 3)}, {'params': 0}, {'flag': 2}, {'materials_root': 0},
                 {'redirect_face': True}, {'redirect_uv': True}, {'mesh': 0}, {'faces_root': 0}, {'points_root': 0},
                 {'uv_root': 0}, {'cursor': 0}, {'packet': 2}, {'state': 5}, {'cursor': CURSOR},
                 {'cursor': UV}, {'cursor': END - 4, 'readonly': True}, {'params': 0x7a0000}]
        depths = ((0, 128, 128), (128, 0, 128), (128, 128, 0), (-1, 128, 128),
                  (1, 1, 1), (127, 127, 127), (10000, 10000, 10000),
                  (21760, 21760, 21760), (0x7fffffff, 0x7fffffff, 2))
        for a, b, c in depths:
            cases.append({'points': (8, 80, a, 16, 16, b, 64, 24, c)})
        boundaries = ((64, 48), (-7, 23), (0, 0), (0x7fffffff, -0x80000000))
        textures = (DEFAULT_UV, (float('nan'), float('inf'), -1., 1e-43, -1e38, 0.0))
        cases += [dict(size=size, texture=uv, cw=0x7f | precision | mode)
                  for size, uv, precision, mode in product(boundaries, textures,
                                                           (0, 0x200, 0x300), (0, 0x400, 0x800, 0xc00))]
        return [row(str(case), self.capture(None, case), {name: self.capture(body, case) for name, body in bodies.items()})
                for case in cases]
