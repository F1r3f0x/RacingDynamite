"""Slot consumption, live record writes and the two automatic radius calculations."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_FPCW, UC_X86_REG_FPTAG,
                               UC_X86_REG_FPSW, UC_X86_REG_FP7)

from font_scan.contract import FTOL, locked_conversion
from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import CANDIDATE, OriginalImage, digest, execute, read_word, row, words

CREATE, REPLACE, SKID, POINT = 0x446d90, 0x447070, 0x41ce20, 0x42e860
CREATE_SHA = '5138ea38cefc534dabee6dc9e3b7f044b3862c27c0cb67a0ff5690ba58333900'
REPLACE_SHA = 'e6a60f23dbf25ccff4b193b43f43e46c65b538dbb94ea16ef802d5859e4da58a'
SKID_SHA = 'b0ac20de784af9906614e5930b4ed9d18288ebe90b31020d0b76696fc442ecd8'
POINT_SHA = '1bb5f85369c742eb5491b7dcfb970d6111adb9d5861121eda491b59467980407'
CURSOR, DESC, OBJECT, MESH, SLOT, END = 0x63c5e8, 0x710000, 0x710180, 0x710200, 0x710400, 0x711000


class RadiusOracle(OriginalImage):
    def __init__(self, root, create):
        self.create = create
        if create:
            super().__init__(root, CREATE, 285, CREATE_SHA, SKID, 0x41ce65, 128, SKID_SHA)
        else:
            super().__init__(root, REPLACE, 217, REPLACE_SHA, POINT, 0x42e8ff, 497, POINT_SHA)
        self.runtime = locked_conversion(root, self.image)
        self.targets = {'__ftol': FTOL}
        self.bindings = {'_g_lisaNextFreeObjectSlot': CURSOR} if create else {}

    def linked_body(self, raw):
        name = '_Lisa_CreateDynamicObject' if self.create else '_Lisa_SetDynamicObjectMesh'
        return bind_body(Coff(raw).function(name), CANDIDATE, self.targets, self.bindings)

    def observe(self, code, mode, coords=(3, 0, -4), control=0x37f, overlap=0):
        create = self.create
        desc = END if mode in ('exhausted', 'bad-desc') else OBJECT + overlap if mode == 'overlap' else DESC
        obj = END - overlap if mode == 'bad-object' else OBJECT
        mesh = END if mode in ('explicit', 'bad-mesh') else END - overlap if mode == 'bad-vertex' else MESH
        radius = 0x9876fedc if mode == 'explicit' else 0x1234ffff
        args = (desc, mesh, 0x225577, 0x234589ab, -2, radius, 0x3456cdef)
        e = self.mapped(args, code)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        if mode == 'live':
            e.reg_write(UC_X86_REG_FP7, (0xc000000000000000, 0x3fff))
            e.reg_write(UC_X86_REG_FPTAG, 0x3fff)
            e.reg_write(UC_X86_REG_FPSW, 7 << 11)
        e.mem_map(DESC, END - DESC)
        e.mem_write(DESC, b'\xcc' * 4096)
        e.mem_write(CURSOR, words(END if mode == 'bad-cursor' else SLOT))
        e.mem_write(SLOT, words(-1 if mode == 'exhausted' else obj, -1))
        if desc < END:
            e.mem_write(desc, words(obj, 57, -44, 80, 0x12345678, -2, 0x98765432, 7))
        if mesh < END:
            count = -8 if mode == 'negative' else len(coords) // 3
            e.mem_write(mesh, words(count, 9, *coords)[:END - mesh])
        trace, conversions = [], []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))
            if mode == 'reload' and op == 'r' and address == MESH + 16:
                uc.mem_write(MESH + 8, words(5, 12, 0))

        def converted(uc, pc, size, data):
            conversions.append(uc.reg_read(UC_X86_REG_EAX))
            trace.append(('converted', conversions[-1], uc.reg_read(UC_X86_REG_FPCW)))

        e.hook_add(UC_HOOK_CODE, converted, begin=FTOL + 38, end=FTOL + 38)
        for start, end in ((CURSOR, CURSOR + 3), (DESC, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=start, end=end)
        faults = execute(e, (CREATE if create else REPLACE) if code is None else CANDIDATE, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        cursor = read_word(e, CURSOR)
        fp = (e.reg_read(UC_X86_REG_FPCW), e.reg_read(UC_X86_REG_FPTAG), e.reg_read(UC_X86_REG_FPSW) >> 11 & 7)
        if mode == 'live':
            fp += (e.reg_read(UC_X86_REG_FP7),)
        if code is None:
            if mode == 'exhausted':
                assert not faults and result == 0xffffffff and cursor == SLOT
            elif mode.startswith('bad-'):
                assert len(faults) == 1
                if create and mode != 'bad-cursor':
                    assert cursor == SLOT + 4
            else:
                assert not faults and result == 0 and cursor == SLOT + 4 * create
                expected_fp = (control, 0x3fff, 7) if mode == 'live' else (control, 0xffff, 0)
                assert fp[:3] == expected_fp
                if mode == 'geometry' and coords == (496967, 836859, 8357) and control == 0x7f:
                    assert conversions == [973334 if create else 973333]
                if mode != 'overlap':
                    assert e.mem_read(obj + 4, 8) == words(mesh, 0x225577)
                    assert read_word(e, desc + 28) == (0 if create else 7)
                    assert read_word(e, obj + 38) == (0 if create else 0xcccccccc)
                    assert e.mem_read(obj + 30, 4) == b'\xab\x89\xfe\xff'
                expected = dict(normal=5, explicit=0xfedc, negative=0xfc18, empty=0xfc18,
                                reload=13, skipped=0xfc18, live=5)
                if mode in expected:
                    assert int.from_bytes(e.mem_read(obj + 34, 2), 'little') == expected[mode]
        return dict(final=dict(memory=digest(e.mem_read(DESC, END - DESC)), cursor=cursor, result=result,
                               faults=faults, fp=fp, conversions=conversions), accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('normal', 'explicit', 'reload', 'live', 'negative', 'bad-desc', 'bad-mesh')]
        if self.create:
            cases += [('exhausted',), ('bad-cursor',)]
        cases += [('empty', ()), ('skipped', (-2**31, 0, 0))]
        cases += [('bad-object', (), 0x37f, n) for n in (0, 4, 8, 12, 20, 26, 30, 32, 34, 36)]
        cases += [('bad-vertex', (3, 4, 5), 0x37f, n) for n in (4, 8, 12, 16)]
        cases += [('overlap', (3, 0, 4), 0x37f, n) for n in range(-32, 43, 2)]
        cases += [('geometry', coords, 0x7f | precision << 8 | rounding << 10)
                  for precision in (0, 2, 3) for rounding in range(4)
                  for coords in ((0, 0, 0), (3, 4, -12, 0, 0, 1, 7, -7, 7), (65536, 272, -13),
                                 (2**31 - 1, 0, 0), (-2**31, -2**31, 1), (17013, -2783964, 190334),
                                 (496967, 836859, 8357), (773965, 1303305, 13015),
                                 (1, 17, 1463, 3, 4, 5, 42, -333, 19661))]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
