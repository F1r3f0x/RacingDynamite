"""Point particle motion and publication at the renderer boundary."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG, UC_X86_REG_FPSW)

from font_scan.contract import FTOL, locked_conversion
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

POINT, GATEWAY = 0x42e860, 0x434190
POINT_SHA = '1bb5f85369c742eb5491b7dcfb970d6111adb9d5861121eda491b59467980407'
GATEWAY_SHA = '8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e'
SET, PLACE, UPDATE, HIDE, LOG = 0x447070, 0x446eb0, 0x446f30, 0x447150, 0x45b5c0
GEOMETRY, DESCRIPTORS, SCALE, ERRORS = 0x528800, 0x54f994, 0x47a0f0, 0x4993b4
PARTICLE, DESC, OTHER, END = 0x710000, 0x710100, 0x710200, 0x711000


class PointOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, POINT, 497, POINT_SHA, GATEWAY, 0x4341bc, 496, GATEWAY_SHA)
        self.runtime = locked_conversion(root, self.image)
        assert self.image[SCALE - BASE:SCALE - BASE + 8] == struct.pack('<d', 1 / 1024)
        assert self.image[ERRORS - BASE + 36:ERRORS - BASE + 71] == b'FEL VID LI_MOVEOBJECT HANDLE PLOT\n\0'
        self.targets = dict(_Lisa_SetDynamicObjectMesh=SET, _Lisa_MoveDynamicObject=PLACE,
                            _Lisa_UpdateObjectSpatialGrid=UPDATE, _Lisa_RemoveObjectFromCell=HIDE,
                            _Log_Printf=LOG, __ftol=FTOL)
        self.bindings = dict(_g_sceneryGeometryRecords=GEOMETRY, _g_pSceneryObjectDescriptors=DESCRIPTORS,
                             _g_raceParticleErrors=ERRORS, _g_racePointParticleScale=SCALE)

    def observe(self, code, mode, age=0, limit=1, variant=1, state=0, control=0x037f):
        slot = -1 if mode == 'negative' else 0x40000001 if mode == 'wrap' else 2
        mesh = (GEOMETRY + 800 * slot) & 0xffffffff
        particle = END - 48 if mode == 'bad-age' else PARTICLE
        args = (particle, slot)
        e = self.mapped(args, code)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.mem_map(PARTICLE, END - PARTICLE)
        e.mem_write(PARTICLE, b'\x5a' * 4096)
        e.mem_write(mesh, b'\xcc' * 40)
        e.mem_write(DESCRIPTORS, words((END - 20 if mode == 'bad-descriptor' else DESC) - slot * 32))
        e.mem_write(DESC + 28, words(state))
        e.mem_write(OTHER + 28, words(state))
        motion = (-3101, 4025, -998, -1347, 511, 7663, 831, -90)
        if mode == 'extreme':
            motion = (2**31 - 1, -2**31, 511, 2147483647, -51, -2147483643, 2147483645, -2**31)
        e.mem_write(particle, words(2, *motion, -3571, 0x80000035, variant, age, limit)[:END - particle])
        trace, calls, conversions = [], [], []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))
            if op == 'w' and mode == 'redirect' and address == DESC + 4:
                uc.mem_write(DESCRIPTORS, words(OTHER - slot * 32))

        def boundary(uc, pc, size, data):
            if pc == FTOL + 38:
                conversions.append(uc.reg_read(UC_X86_REG_EAX))
                trace.append(('converted', conversions[-1], uc.reg_read(UC_X86_REG_FPCW)))
                return
            sp = uc.reg_read(UC_X86_REG_ESP)
            count = 7 if pc == SET else 1
            args = struct.unpack('<' + 'I' * count, uc.mem_read(sp + 4, count * 4))
            trace.append(('call', pc, *args))
            calls.append(pc)
            if mode == 'live' and pc in (PLACE, UPDATE):
                uc.mem_write(PARTICLE + 36, words(111, 222))
                uc.mem_write(PARTICLE + 16, words(1, 2, 3))
                uc.mem_write(DESCRIPTORS, words(OTHER - slot * 32))
            uc.reg_write(UC_X86_REG_EAX, 0xffffffff if pc == UPDATE and mode == 'error' else 0)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

        for pc in (SET, PLACE, UPDATE, HIDE, LOG, FTOL + 38):
            e.hook_add(UC_HOOK_CODE, boundary, begin=pc, end=pc)
        for start, end in ((SCALE, SCALE + 7), (DESCRIPTORS, DESCRIPTORS + 3), (mesh, mesh + 39),
                           (PARTICLE, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=start, end=end)
        faults = execute(e, POINT if code is None else CANDIDATE, args)
        fp = (e.reg_read(UC_X86_REG_FPCW), e.reg_read(UC_X86_REG_FPTAG), e.reg_read(UC_X86_REG_FPSW) >> 11 & 7)
        if code is None:
            if mode.startswith('bad-'):
                assert len(faults) == 1
            else:
                assert not faults and fp == (control, 0xffff, 0) and len(conversions) == 2
                expired = limit <= (age + 1 + 2**31) % 2**32 - 2**31
                expected = ([SET] if not age else []) + [UPDATE if state else PLACE]
                if mode == 'error':
                    expected.append(LOG)
                    assert ('call', LOG, ERRORS + 36) in trace
                assert calls == expected + ([HIDE] if expired else [])
                assert read_word(e, particle) == (0 if expired else 2)
                assert read_word(e, particle + 36) == 0x80000035 - 3571
                if not age:
                    assert e.mem_read(mesh, 32) == words(1, 1, 0, 0, 0, 1 + (variant == 1), 0, -3)
                    assert ('call', SET, DESC, mesh, 0, 200, 0, 0, 0) in trace
                if mode == 'normal':
                    assert e.mem_read(DESC + 4, 24) == words(-3, 3, 0, 0, 0, 0)
                    assert e.mem_read(particle + 4, 24) == words(-4448, 4536, 6665, -1093, 421, 6218)
        return dict(final=dict(memory=digest(e.mem_read(PARTICLE, END - PARTICLE)), faults=faults,
                               geometry=bytes(e.mem_read(mesh, 40)).hex(), fp=fp, calls=calls,
                               conversions=conversions), accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('normal', 'negative', 'wrap', 'redirect', 'live', 'bad-age', 'bad-descriptor')]
        cases += [('error', 1, 2, 0, -1), ('normal', 2**31 - 1, 0, 0, 1)]
        cases += [('normal', age, limit, variant, state) for age, limit in ((0, 7), (0, 0), (-1, 0), (2, 4))
                  for state in (0, 1, 2) for variant in (-1, 0, 1, 2)]
        cases += [('extreme', 0, 1, 1, 1, 0x7f | precision << 8 | rounding << 10)
                  for precision in (0, 2, 3) for rounding in range(4)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
