"""Observe menu model descriptor stores, including the pre-sequence stack word."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import CANDIDATE, STACK, OriginalImage, digest, execute, read_word, row, words

PARSE, LOAD, CREATE, ALLOC = 0x410170, 0x40ffe0, 0x45ad80, 0x45ae10
PARSE_SHA = '91c97ad1e50d89a5f7a325ebb9fe28f6c94ce644b4a0d0e3c48affe24c9acd81'
LOAD_SHA = '169f095b3352d6d7e613103b20071b372ad2d53cf81b84edb6f5d2434c6afe57'
CELL, DATA, TABLE, ALT, EMPTY = 0x4c4c50, 0x710000, 0x710400, 0x710600, 0x710800


class DescriptorOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, PARSE, 123, PARSE_SHA, LOAD, 0x41015e, 397, LOAD_SHA)
        self.bindings = dict(_g_menuModelChunkTable=CELL)

    def observe(self, code, mode, length, seed):
        caller = mode == 'loader'
        args = (DATA, EMPTY, EMPTY) if caller else (DATA,)
        e = self.mapped(args, code, caller)
        e.mem_map(DATA, 4096)
        e.mem_write(TABLE, b'\xcd' * 256)
        e.mem_write(STACK - 8, words(seed ^ 0xffffffff, seed))
        e.mem_write(CELL, words(EMPTY + 4096 if mode == 'bad' else TABLE))
        model = b'li00' + words(4, 123)
        sequence = b'li01' + words(length) + bytes(length)
        skip = b'junk' + words(3) + b'abc'
        end = b'lixx'
        stream = sequence + model + model + end
        if mode in ('leading', 'loader'):
            stream = model + stream
        if mode == 'empty':
            stream = end
        if mode == 'skip':
            stream = skip + model + skip + stream
        if mode == 'switch':
            stream = sequence + model + b'li01' + words(4, 0) + model + end
        if mode == 'backward':
            # A negative size walks back to an earlier, skipped part of the stream.
            stream = b'skip' + words(16) + model + end + b'li01' + words(-24)
        e.mem_write(DATA, stream)
        trace, allocations = [], []
        pending = False

        def access(uc, kind, address, size, value, op):
            nonlocal pending
            if op == 'read':
                if address == CELL and pending:
                    uc.mem_write(CELL, words(ALT))
                    pending = False
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            elif address == TABLE and mode == 'redirect':
                pending = True
            trace.append((op, address, size, value & 0xffffffff))

        def service(uc, pc, width, unused):
            sp = uc.reg_read(UC_X86_REG_ESP)
            result = 7
            if pc == ALLOC:
                allocations.append(struct.unpack('<II', uc.mem_read(sp + 4, 8)))
                result = (ALT, ALT + 128, ALT + 256, TABLE)[len(allocations) - 1]
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        for pc in (CREATE, ALLOC):
            e.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
        for start, end in ((CELL, CELL + 95), (DATA, DATA + 4095)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)
        faults = execute(e, LOAD if caller else PARSE if code is None else CANDIDATE, args)
        result = e.reg_read(UC_X86_REG_EAX) if caller else None
        if code is None:
            assert len(faults) == (mode == 'bad')
            if mode == 'loader':
                assert result == 3 and allocations[-1] == (7, 36)
                assert e.mem_read(TABLE, 12) == words(DATA + 8, 0x410147, 0x410147)
            if mode == 'leading':
                assert e.mem_read(TABLE, 12) == words(DATA + 8, seed, seed)
            if mode == 'normal':
                assert e.mem_read(TABLE, 12) == words(DATA + length + 16, DATA + 8, length // 4)
            if mode == 'backward':
                assert e.mem_read(TABLE, 12) == words(DATA + 16, DATA + 32, -6)
            if mode == 'redirect':
                assert e.mem_read(ALT + 4, 8) == words(DATA + 8, length // 4)
        return dict(final=dict(result=result, faults=faults, allocations=allocations,
                               table=read_word(e, CELL), records=digest(e.mem_read(DATA, 4096))),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode, n, 0x76543210) for mode in ('normal', 'redirect', 'switch', 'skip')
                 for n in (0, 1, 3, 4, 7, 8, 16, 63)]
        cases += [('leading', 8, seed) for seed in (0, 1, 0x12345678, 0x80000000, 0xffffffff)]
        cases += [(mode, 8, 0xcafeface) for mode in ('backward', 'empty', 'loader', 'bad')]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
