"""Compare pool allocation and teardown at the Windows heap boundaries."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

CALLOC, ALLOC, SEGMENTS = 0x45afb0, 0x45ae10, 0x41b360
CALLOC_SHA = '88d0c84044e0246ad43e9f032bb0327d96d08b424dd69478acdf3b46497ef096'
SEGMENTS_SHA = 'b256cd74b4cc5bae9c457874738a7ba2fc60bcc97c468ea9b3f7633d9aad78a2'
DESTROY, MENU, FREE = 0x45b080, 0x410920, 0x4693b0
DESTROY_SHA = '5d94bbebd22cf4806b9abdee9a916457043581b24f1fe69b907c320596cb7e62'
MENU_SHA = '3fab2d601faf4562d00ec658f09122a61b13b425a7bd6d98d230628d056a5306'
ROOTS, MENU_ID = 0x63c6a0, 0x63a300
TRACK_ID, PLACEMENT, OUTPUT = 0x55307c, 0x54f9cc, 0x552e40
PAGE, END, HEAP = 0x710000, 0x716000, 0x711000


def resume(uc, sp, value):
    uc.reg_write(UC_X86_REG_EAX, value)
    uc.reg_write(UC_X86_REG_ESP, sp + 4)
    uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))


class CallocOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, CALLOC, 67, CALLOC_SHA, SEGMENTS, 0x41b37b, 150, SEGMENTS_SHA)
        self.targets = dict(_Mem_Alloc=ALLOC)
        self.bindings = {}

    def observe(self, code, mode, size=8, offset=0):
        caller = mode.startswith('track')
        pool = 3
        destination = HEAP + offset
        if mode == 'failure':
            destination = 0
        if mode == 'fault':
            destination = END - offset
        args = () if caller else (pool, size)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(PAGE, b'\xa5' * (END - PAGE))
        if caller:
            e.mem_write(TRACK_ID, words(pool))
            e.mem_write(PLACEMENT, words(PAGE))
            e.mem_write(PAGE, words(size, 0, 0xabcdef12, 0, 0, 0, 0, 0x12345678))
        trace, calls = [], []

        def alloc(uc, pc, length, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            owner, count = struct.unpack('<II', uc.mem_read(sp + 4, 8))
            calls.append((owner, count))
            if mode == 'track-change':
                uc.mem_write(PAGE, words(1))
            result = destination if owner == pool else HEAP + 0x2000
            trace.append(('alloc', owner, count, result))
            resume(uc, sp, result)

        def write(uc, kind, address, length, value, data):
            trace.append(('write', address, length, value & 0xffffffff))

        e.hook_add(UC_HOOK_CODE, alloc, begin=ALLOC, end=ALLOC)
        e.hook_add(UC_HOOK_MEM_WRITE, write, begin=PAGE, end=END - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, write, begin=OUTPUT, end=OUTPUT)
        start = SEGMENTS if caller else CALLOC if code is None else CANDIDATE
        faults = execute(e, start, args)
        result = read_word(e, OUTPUT) if caller else None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            count = (size * 12) & 0xffffffff if caller else size
            assert calls == [(pool, count)]
            if mode == 'fault':
                assert faults and faults[0][1] == END
            else:
                assert not faults and result == destination
                if caller and size:
                    assert e.mem_read(HEAP, 12) == words(14, 0xcd, 0xab)
                    assert read_word(e, PAGE + 8) == 0xf12
                    if size == 2:
                        expected = words(0, 0, 0) if mode == 'track-change' else words(5, 0x34, 0x12)
                        assert e.mem_read(HEAP + 12, 12) == expected
                elif destination and not caller:
                    assert e.mem_read(destination - 1, count + 2) == b'\xa5' + bytes(count) + b'\xa5'
                    assert [t[2] for t in trace[1:]] == [4] * (count // 4) + [1] * (count % 4)
                elif not caller:
                    assert len(trace) == 1
        return dict(final=dict(result=result, faults=faults, calls=calls, arena=digest(e.mem_read(PAGE, END - PAGE))),
                    accesses=trace)

    def compare(self, variants):
        cases = [('zero', size, offset) for offset in range(4) for size in (*range(10), 15, 31, 256)]
        cases += [('failure', count) for count in (0, 1, 4096, 0xffffffff)]
        cases += [('fault', count, offset) for count, offset in ((12, 8), (7, 6), (0xffffffff, 16))]
        cases += [('track', n) for n in (0, 1, 2)] + [('track-change', 2)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]


class DestroyOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, DESTROY, 182, DESTROY_SHA, MENU, 0x410926, 15, MENU_SHA)
        assert self.image[ROOTS - BASE:ROOTS + 1024 - BASE] == bytes(1024)
        self.targets = dict(_free=FREE)
        self.bindings = dict(_g_memPools=ROOTS)

    def observe(self, code, mode, index=2, page=0, block=0, record=0):
        caller = mode == 'menu'
        slot = ROOTS + index * 4
        args = () if caller else (index,)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(MENU_ID, words(index))
        e.mem_write(slot, words(PAGE))
        page_cell = PAGE + 64 + page * 4
        block_cell = HEAP + block * 4
        records = HEAP + 0x200
        payload = HEAP + 0x1000
        first = records + 8 * record
        if mode != 'empty':
            e.mem_write(page_cell, words(HEAP))
        if mode not in ('empty', 'page'):
            e.mem_write(block_cell, words(records))
            e.mem_write(first, words(payload, 0xffffffff))
        if mode in ('mixed', 'menu', 'live', 'late-fault'):
            e.mem_write(records + 8, words(payload + 16, 0, 0, 3, payload + 64, 5))
            e.mem_write(HEAP + 252, words(records + 256))
            e.mem_write(records + 256 + 120, words(payload + 80, 4))
            e.mem_write(PAGE + 316, words(HEAP + 0x400))
        if mode == 'null':
            e.mem_write(slot, words(0))
        if mode == 'late-fault':
            e.mem_write(HEAP + 252, words(END))
        trace, releases = [], []

        def release(uc, address, length, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            pointer = read_word(uc, sp + 4)
            releases.append(pointer)
            trace.append(('free', pointer, read_word(uc, slot)))
            if mode == 'live' and len(releases) == 1:
                # Replacing the roots does not dislodge the cached current objects.
                uc.mem_write(slot, words(PAGE + 0x400))
                uc.mem_write(page_cell, words(0))
                uc.mem_write(block_cell, words(0))
                uc.mem_write(records + 12, words(7))
                uc.mem_write(records + 28, words(0))
            resume(uc, sp, 0x12345678)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = read_word(uc, address)
            trace.append((op, address, size, value & 0xffffffff))

        for lo, hi in ((ROOTS, ROOTS + 1023), (PAGE, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=lo, end=hi)
        e.hook_add(UC_HOOK_CODE, release, begin=FREE, end=FREE)
        start = MENU if caller else DESTROY if code is None else CANDIDATE
        faults = execute(e, start, args)
        result = None if faults or caller else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            if mode in ('null', 'late-fault'):
                assert faults and faults[0][1] == (64 if mode == 'null' else END + 4)
                assert read_word(e, slot) == (0 if mode == 'null' else PAGE)
            else:
                assert not faults and (caller or result == 1)
                assert not read_word(e, slot) and trace[-1] == ('write', slot, 4, 0)
                expected = [payload, records, HEAP, PAGE]
                if mode in ('menu', 'mixed', 'live'):
                    expected = ([payload, payload + 16, 0] if mode == 'live' else [payload, 0, payload + 64])
                    expected += [records, payload + 80, records + 256, HEAP, HEAP + 0x400, PAGE]
                elif mode == 'empty':
                    expected = [PAGE]
                elif mode == 'page':
                    expected = [HEAP, PAGE]
                assert releases == expected
        return dict(final=dict(result=result, faults=faults, releases=releases,
                               roots=digest(e.mem_read(ROOTS, 1024)), arena=digest(e.mem_read(PAGE, END - PAGE))),
                    accesses=trace)

    def compare(self, variants):
        cases = [('single', slot, page, block, record) for slot in (0, 255)
                  for page in (0, 63) for block in (0, 63) for record in (0, 15)]
        cases += [(mode,) for mode in ('empty', 'page', 'mixed', 'live', 'null', 'late-fault')]
        cases += [('menu', index) for index in (0, 1, 127, 255)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
