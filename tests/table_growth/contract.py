"""Check growth through the original tracked allocator and live table control."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

GROW, TRACKED = 0x45F560, 0x45F4C0
MALLOC, FREE = 0x469400, 0x4693B0
CALLS = {'_malloc': MALLOC, '_free': FREE}
CONTROL, OLD, NEW, OTHER, END = 0x51FC88, 0x710040, 0x711040, 0x712040, 0x714000


class GrowthOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, GROW, 133, 'c70cf873d3217422a169e38c5ba292d11bad39e619c1873c813d5830be610d82',
                         TRACKED, 0x45F4E4, 151, 'eb1b0a07ea378bab1a4d2239fcf07a71a725fe445bcdaf762b63cc3635caa663')
        assert self.image[CONTROL - BASE:CONTROL - BASE + 16] == bytes(16)

    def observe(self, code, mode, capacity):
        caller = mode == 'tracked'
        args = (31,) if caller else (CONTROL,)
        e = self.mapped(args, code, caller=caller)
        e.mem_map(0x710000, 0x4000)
        e.mem_write(0x710000, b'\xcc' * 0x4000)
        old = {'empty': 0, 'read-fault': END - 4}.get(mode, OLD)
        new = {'fail': 0, 'overlap': OLD + 4, 'write-fault': END - 8}.get(mode, NEW)
        e.mem_write(OLD, words(731, 197, 283, 364))
        e.mem_write(CONTROL, words(capacity, 0xAABBCCDD, capacity, old))
        trace, allocated, freed = [], [], []
        changed = False

        def access(uc, kind, address, size, value, op):
            nonlocal changed
            if not (CONTROL <= address < CONTROL + 16 or 0x710000 <= address < END):
                return
            if op == 'read':
                if mode == 'redirect-copy' and address == OLD + 4:
                    uc.mem_write(CONTROL + 12, words(OTHER))
                    changed = True
                if mode == 'shorten-clear' and address == CONTROL + 8 and trace[-1][:2] == ('write', NEW + 12):
                    uc.mem_write(CONTROL + 8, words(1))
                    changed = True
                value = read_word(uc, address)
            trace.append((op, address, size, value))

        def heap(uc, address, size, data):
            argument = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
            if address == FREE:
                trace.append(('free', argument))
                freed.append(argument)
                return
            reply = NEW + 8192 if allocated else new
            allocated.append(argument)
            trace.append(('malloc', argument, reply))
            if mode == 'changed-capacity':
                uc.mem_write(CONTROL + 8, words(1))
            uc.reg_write(UC_X86_REG_EAX, reply)

        for address in (MALLOC, FREE):
            e.mem_write(address, b'\xc3')
            e.hook_add(UC_HOOK_CODE, heap, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        entry = TRACKED if caller else CANDIDATE if code is not None else GROW
        faults = execute(e, entry, args)
        result = e.reg_read(UC_X86_REG_EAX) if caller and not faults else None
        if code is None:
            assert allocated[0] == (capacity + 1000) * 4 & 0xFFFFFFFF
            if mode in ('read-fault', 'write-fault', 'fail'):
                assert not freed and len(faults) == 1 and faults[0][1] == (0 if mode == 'fail' else END)
            else:
                assert not faults and freed == [old]
                assert changed == (mode in ('redirect-copy', 'shorten-clear'))
                if caller or mode == 'normal':
                    assert e.mem_read(NEW, 12) == words(731, 197, 283)
                    assert e.mem_read(NEW + 12, 4000) == bytes(4000)
                    assert read_word(e, NEW + 4012) == 0xCCCCCCCC
                if caller:
                    assert allocated == [4012, 31] and result == NEW + 8192
                    assert read_word(e, CONTROL) == capacity
                if mode == 'overlap':
                    assert e.mem_read(new, 12) == words(731, 731, 731)
                if mode == 'redirect-copy':
                    assert read_word(e, OTHER + 4) == 197
                if mode == 'shorten-clear':
                    assert read_word(e, CONTROL + 8) == 1001 and read_word(e, NEW + 4004) == 0xCCCCCCCC
        return dict(final=dict(control=bytes(e.mem_read(CONTROL, 16)).hex(), result=result,
                               heap=digest(e.mem_read(0x710000, 0x4000)), faults=faults,
                               allocated=allocated, freed=freed), accesses=trace)

    def compare(self, variants):
        cases = [('normal', 3), ('empty', 0), ('negative', -2), ('zero-request', -1000),
                 ('changed-capacity', 3), ('overlap', 3), ('redirect-copy', 3), ('shorten-clear', 3),
                 ('read-fault', 3), ('read-fault', 0x7FFFFFFE), ('write-fault', 3), ('fail', 3), ('fail', 0), ('tracked', 3)]
        results = []
        for mode, capacity in cases:
            case = row(f'{mode}-{capacity}', self.observe(None, mode, capacity),
                       {role: self.observe(code, mode, capacity) for role, code in variants.items()})
            if mode == 'tracked':
                assert not case['comparisons']['negative']['final_equal']
            results.append(case)
        return results
