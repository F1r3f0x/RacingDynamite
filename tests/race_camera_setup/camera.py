"""Check the stage-two chase camera records and the reset of the global view."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG, UC_X86_REG_FP7)

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

ENTRY, STAGE, CALLOC, FATAL = 0x41e740, 0x418be0, 0x45afb0, 0x446560
COUNT, POOL, TOTAL, RACERS, CONFIGS = 0x6192f0, 0x55307c, 0x494980, 0x5daffc, 0x5daff4
VIEW = (0x5532c0, 0x5532b8, 0x553288, 0x6192f8, 0x619318, 0x619308)
NUMBERS, RESET = 0x479950, 0x5532b0
CARS, RECORDS, END = 0x700100, 0x71f100, 0x720000


class Config(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 589, 'ad5bf4b2fdbb6c442bebcbe79b23996a42f33243cd0f557aecdcb0fc6d3204ed',
                         STAGE, 0x418c12, 96, '0e262c486030b369fec444623715996f812baa919ef15c119f30bde95d145ead')
        self.targets = dict(_Mem_Calloc=CALLOC, _Mem_FatalOutOfMemory=FATAL)
        self.bindings = dict(_g_NumRacers=COUNT, _g_raceMemoryPool=POOL, _g_raceMemoryBytesAllocated=TOTAL,
                             _g_pGameRacerStates=RACERS, _g_pVehicleConfigs=CONFIGS, _g_raceConfirmDialogActive=RESET,
                             _g_CameraPosX=VIEW[0], _g_CameraPosY=VIEW[1], _g_CameraPosZ=VIEW[2],
                             _g_CameraAngleX=VIEW[3], _g_CameraAngleY=VIEW[4], _g_CameraAngleZ=VIEW[5],
                             _g_raceVehicleConfigNumbers=NUMBERS)
        assert self.image[NUMBERS-BASE:NUMBERS-BASE+64] == struct.pack('<8d', 420, 450, 1400, 25, 0, -0.5, 25600, 0)

    def observe(self, code, kind, initial, live, angle, cw):
        e = self.mapped((), code, caller=(kind == 'stage'))
        e.mem_map(CARS-256, END-(CARS-256))
        e.mem_write(RECORDS-256, b'\xa5'*4096)
        e.mem_write(COUNT, words(initial))
        e.mem_write(POOL, words(-3))
        e.mem_write(TOTAL, words(-250))
        e.mem_write(RACERS, words(0 if kind == 'missing' else CARS))
        e.mem_write(CONFIGS, words(0xdeadbeef))
        e.mem_write(RESET, words(37))
        for address in VIEW:
            e.mem_write(address, b'\xa7'*8)
        for i in range(6):
            r = CARS+i*0x484c
            e.mem_write(r, struct.pack('<ddd', 200.0+i, -0.0 if not i else i-1/3, -200.25+i))
            e.mem_write(r+0xf8, struct.pack('<d', angle if not i else (i-2)*0.464387209875))
            e.mem_write(r+0x110, words(0x12345+i, 0x7ff01234))
        e.reg_write(UC_X86_REG_FPCW, cw)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        if kind == 'stack':
            e.reg_write(UC_X86_REG_FP7, (0x9000000000000000, 0x4001))
            e.reg_write(UC_X86_REG_FPSW, 0x3800)
            e.reg_write(UC_X86_REG_FPTAG, 0x3fff)

        events = []

        def service(uc, pc, size, user):
            sp = uc.reg_read(UC_X86_REG_ESP)
            if pc == CALLOC:
                args = (read_word(uc, sp+4), read_word(uc, sp+8))
                events.append(('allocate', args))
                uc.mem_write(COUNT, words(live))
                uc.mem_write(TOTAL, words(-199))
                uc.reg_write(UC_X86_REG_EAX, 0 if kind in ('fatal', 'recovery') else RECORDS)
            else:
                events.append(('fatal', read_word(uc, CONFIGS), read_word(uc, TOTAL)))
                if kind == 'recovery':
                    uc.mem_write(CONFIGS, words(RECORDS))
                    uc.mem_write(COUNT, words(1))
                else:
                    uc.emu_stop()
            uc.reg_write(UC_X86_REG_ECX, 0xaaaaaaaa)
            uc.reg_write(UC_X86_REG_EDX, 0xbbbbbbbb)

        def access(uc, what, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            events.append((op, address, size, value & ((1 << (8*size))-1)))
            if op == 'write' and address == RECORDS+0x88 and kind == 'shrink':
                uc.mem_write(COUNT, words(1))
                uc.mem_write(CARS+0xf8, struct.pack('<d', 17.25))

        for pc in self.targets.values():
            e.mem_write(pc, b'\xc3')
            e.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 'read'), (UC_HOOK_MEM_WRITE, 'write')):
            e.hook_add(hook, access, op, begin=0x490000, end=END-1)
        if kind == 'stage':
            # Execute the original stage dispatcher around the tested body.
            # Bound the unrelated initializers and observe all progress calls.
            def stage_call(uc, pc, size, user):
                percent = read_word(uc, uc.reg_read(UC_X86_REG_ESP)+4) if pc == 0x418a60 else None
                events.append(('stage', pc, percent))
                uc.reg_write(UC_X86_REG_EAX, 0xcccccccc)
                uc.reg_write(UC_X86_REG_ECX, 0xaaaaaaaa)
                uc.reg_write(UC_X86_REG_EDX, 0xbbbbbbbb)

            for pc in (0x41b360, 0x416250, 0x418a60, 0x41b400, 0x41d190, 0x41f9b0, 0x41b470):
                e.mem_write(pc, b'\xc3')
                e.hook_add(UC_HOOK_CODE, stage_call, begin=pc, end=pc)
            faults = execute(e, STAGE)
            assert [a[2] for a in events if a[0] == 'stage' and a[1] == 0x418a60] == [34, 40, 46, 52, 60, 70]
        elif kind == 'fatal':
            e.emu_start(ENTRY if code is None else CANDIDATE, 0, count=20000)
            assert e.reg_read(UC_X86_REG_EIP) == FATAL
            faults = []
        else:
            faults = execute(e, ENTRY if code is None else CANDIDATE)
        if kind == 'stack':
            assert e.reg_read(UC_X86_REG_FP7) == (0x9000000000000000, 0x4001)
        view = [struct.unpack('<d', e.mem_read(addr, 8))[0] for addr in VIEW]
        if code is None:
            assert ('allocate', (0xfffffffd, (initial*200) & 0xffffffff)) in events
            charge = (live*200-199) & 0xffffffff
            assert read_word(e, TOTAL) == charge
            assert bool(faults) == (kind == 'missing')
            if kind == 'fatal':
                assert events[-1] == ('fatal', 0, charge)
            if not faults and kind != 'fatal':
                assert view == [25600, 0, 25600, 0, 0, 0] and read_word(e, RESET) == 0
                count = 1 if kind in ('recovery', 'shrink') else max(live, 0)
                for i in range(count):
                    r, c = CARS+i*0x484c, RECORDS+i*200
                    assert e.mem_read(c+0x40, 40) == struct.pack('<dd4id', 420, 450, 400, 400, 200, 164, 25)
                    if i == 0 and abs(angle) == 1e25 and cw == 0x37f:
                        assert struct.unpack('<d', e.mem_read(c+120, 8))[0] == -200*angle
                        assert struct.unpack('<d', e.mem_read(c+136, 8))[0] == -200*angle
                    assert e.mem_read(c+0x80, 8) == e.mem_read(r+8, 8)
                    assert e.mem_read(c+0xa8, 8) == e.mem_read(r+0xf8, 8)
                    assert e.mem_read(c+0xb0, 8) == e.mem_read(r+0x110, 8)
                assert e.mem_read(RECORDS+200*count, 16) == b'\xa5'*16
        return dict(final=dict(faults=faults, heap=digest(e.mem_read(CARS-256, END-(CARS-256))),
                               shared=digest(e.mem_read(0x490000, 0x1b0000)),
                               control=e.reg_read(UC_X86_REG_FPCW), status=e.reg_read(UC_X86_REG_FPSW),
                               tags=e.reg_read(UC_X86_REG_FPTAG)),
                    accesses=events)

    def compare(self, variants):
        cases = [('angle', 2, 2, a, 0x7f+pc+rc) for a in
                 (0, -0.0, 1.5707963267948966, -0.353512, -1e25, 1e25, float('inf'), float('nan'))
                 for pc in (0, 0x200, 0x300) for rc in (0, 0x400, 0x800, 0xc00)]
        cases.extend(('count', n, m, -1.75, 0x37f) for n, m in
                     [(-1, -1), (0, 0), (1, 6), (6, 1), (1, 0), (-2147483648, 1), (2147483647, -1)])
        cases.extend((k, 3, 3, 0.625, 0x27f) for k in ('fatal', 'recovery', 'missing', 'stack', 'shrink', 'stage'))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
