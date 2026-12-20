"""Allocation, 700 skid descriptors, failure prefixes and the live cursor."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, STOP, OriginalImage, execute, read_word, row, words

SKID, SCENERY = 0x41ce20, 0x41cd70
SKID_SHA = 'b0ac20de784af9906614e5930b4ed9d18288ebe90b31020d0b76696fc442ecd8'
SCENERY_SHA = 'a29491bed5b486d79fc659b3c2a83b3b6061237f2166a57ce75ce08123388f9b'
CALLOC, CREATE, FATAL, LOG, EXIT = 0x45afb0, 0x446d90, 0x446560, 0x45b5c0, 0x4697e0
POOL, TOTAL, TABLE, MESH, MESSAGE, CURSOR = 0x55307c, 0x494980, 0x563cec, 0x5dfe70, 0x498f58, 0x5532f0
FIRST, SECOND = 0x710000, 0x720000


class SkidOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, SKID, 128, SKID_SHA, SCENERY, 0x41cd73, 167, SCENERY_SHA)
        self.targets = dict(_Mem_Calloc=CALLOC, _Lisa_CreateDynamicObject=CREATE,
                            _Mem_FatalOutOfMemory=FATAL, _Log_Printf=LOG, _exit=EXIT)
        self.bindings = dict(_g_raceMemoryPool=POOL, _g_raceMemoryBytesAllocated=TOTAL,
                             _g_pSkidObjectDescriptors=TABLE, _g_skidGeometryRecords=MESH,
                             _g_skidObjectLimitMessage=MESSAGE, _g_skidObjectCursor=CURSOR)
        assert self.image[MESSAGE - BASE:MESSAGE - BASE + 29] == b'Maximum of objects reached!\n\0'

    def observe(self, code, mode, index=-1):
        e = self.mapped((), code)
        e.mem_write(POOL, words(-3))
        e.mem_write(TOTAL, words(-7))
        e.mem_write(TABLE, words(0x55555555))
        e.mem_write(CURSOR, words(46))
        trace, created, terminal = [], [], []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = read_word(uc, address)
            trace.append((op, address, size, value))

        def service(uc, pc, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            count = {CALLOC: 2, CREATE: 7, FATAL: 0, LOG: 1, EXIT: 1}[pc]
            args = struct.unpack('<' + 'I' * count, uc.mem_read(sp + 4, 4 * count)) if count else ()
            trace.append(('call', pc, *args))
            result = 0
            if pc == CALLOC:
                result = 0 if mode.startswith('null') else FIRST
                if mode == 'rebase':
                    uc.mem_write(TOTAL, words(0x7fffffff))
            if pc == CREATE:
                i = len(created)
                created.append(args)
                if i == index:
                    if mode == 'rebase':
                        uc.mem_write(TABLE, words(SECOND))
                    elif mode == 'other':
                        result = 0xfffffffe
                    else:
                        result = 0xffffffff
            if pc in (FATAL, EXIT) and mode not in ('null-return', 'exit-return'):
                terminal.append(pc)
                uc.emu_stop()
                return
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

        for pc in self.targets.values():
            e.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
        for start in (POOL, TOTAL, TABLE, CURSOR):
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=start, end=start + 3)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=start, end=start + 3)
        entry = SKID if code is None else CANDIDATE
        if mode in ('null', 'limit'):
            e.emu_start(entry, STOP, count=50000)
        else:
            assert not execute(e, entry)
        cursor = read_word(e, CURSOR)
        total = read_word(e, TOTAL)
        if code is None:
            assert trace[:2] == [('r', POOL, 4, 0xfffffffd), ('call', CALLOC, 0xfffffffd, 0x5780)]
            assert total == (0x8000577f if mode == 'rebase' else 0x5779)
            assert cursor == (46 if terminal else 0)
            assert len(created) == (index + 1 if mode == 'limit' else 0 if mode == 'null' else 700)
            for i, args in enumerate(created):
                base = SECOND if mode == 'rebase' and i > index else 0 if mode == 'null-return' else FIRST
                assert args == (base + i * 32, MESH, 0, 0, 0, 0xffffffff, 0)
            if mode == 'null':
                assert terminal == [FATAL]
            if mode == 'limit':
                assert terminal == [EXIT] and trace[-2:] == [('call', LOG, MESSAGE), ('call', EXIT, 1)]
        return dict(final=dict(cursor=cursor, total=total, table=read_word(e, TABLE),
                               count=len(created), terminal=terminal), accesses=trace)

    def compare(self, variants):
        cases = [('normal',), ('null',), ('null-return',), ('other', 19), ('exit-return', 7)]
        cases += [(mode, i) for mode in ('rebase', 'limit') for i in (0, 1, 350, 699)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
