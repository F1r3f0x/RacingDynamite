"""Compare insertion and growth through both sides of their recursive calls."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

INSERT, GROW = 0x463950, 0x4639A0
INSERT_HASH = '1a7118d2ffbcae7aa7ca22278d0cb7d73bcf1206b3c8f7cb5f3ef30e4e5fc151'
GROW_HASH = '83f2eed8a8728d940f6d19f8bf16fd5284261548b70224b6d7335169274d5d3b'
CONTROL, OLD, REDIRECT, HEAP, END = 0x520370, 0x710000, 0x710100, 0x711000, 0x712000
MALLOC, FREE = 0x469400, 0x4693B0
INSERT_CALLS = {'_Gfx_GrowNamePairs': GROW}
GROW_CALLS = {'_Gfx_InsertNamePair': INSERT, '_malloc': MALLOC, '_free': FREE}


class PairOracle(OriginalImage):
    def __init__(self, root, function):
        if function == INSERT:
            super().__init__(root, INSERT, 79, INSERT_HASH, GROW, 0x4639FC, 120, GROW_HASH)
        else:
            super().__init__(root, GROW, 120, GROW_HASH, INSERT, 0x463993, 79, INSERT_HASH)
        self.function = function
        assert self.image[CONTROL - BASE:CONTROL - BASE + 16] == bytes(16)

    def observe(self, code, operation, mode):
        capacity = {'negative': -2, 'empty': 0}.get(mode, 4)
        count = {'overflow': 0x7FFFFFFF, 'nested': 2, 'failure': 2}.get(mode, 1)
        key = 3 if mode == 'duplicate' else 11
        args = (key, 0 if mode == 'zero-id' else 111, CONTROL) if operation == INSERT else (CONTROL,)
        # Route every recursive call from the other original function to this variant.
        e = self.mapped(args, code, caller=True)
        e.mem_map(OLD, END - OLD)
        e.mem_write(HEAP, b'\xaa' * 4096)
        e.mem_write(CONTROL, words(capacity, count, 3, END if mode == 'bad-storage' else OLD))
        e.mem_write(OLD, words(7, 107 if count == 2 else 0, 0, 0, 0, 0, 3, 103))
        trace, sizes, freed = [], [], []
        pending = False

        def memory(uc, kind, address, size, value, op):
            nonlocal pending
            if not (CONTROL <= address < CONTROL + 16 or OLD <= address < END):
                return
            if op == 'write' and mode == 'redirect' and address == OLD:
                pending = True
            if op == 'read':
                if pending and address == CONTROL + 12:
                    uc.mem_write(address, words(REDIRECT))
                    pending = False
                value = read_word(uc, address)
            trace.append((op, address, size, value))

        def allocator(uc, address, size, data):
            argument = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
            if address == FREE:
                freed.append(argument)
                trace.append(('free', argument))
            else:
                reply = 0 if mode == 'failure' else HEAP + len(sizes) * 512
                sizes.append(argument)
                trace.append(('malloc', argument, reply))
                uc.reg_write(UC_X86_REG_EAX, reply)
                if mode == 'live':
                    uc.mem_write(CONTROL, words(6, 0, 5))

        for address in (MALLOC, FREE):
            e.mem_write(address, b'\xc3')
            e.hook_add(UC_HOOK_CODE, allocator, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, memory, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, memory, 'write')
        entry = CANDIDATE if operation == self.function and code is not None else operation
        faults = execute(e, entry, args)
        control = bytes(e.mem_read(CONTROL, 16))
        if code is None:
            if mode in ('failure', 'bad-storage'):
                assert len(faults) == 1 and not freed
            else:
                assert not faults
                if mode == 'nested':
                    assert sizes == [64, 128] and freed == [HEAP, OLD]
                    assert control == words(16, 8, 15, HEAP + 512)
                    for key in (3, 7, 11):
                        assert e.mem_read(HEAP + 512 + key * 8, 8) == words(key, 100 + key)
                if mode == 'duplicate':
                    assert not sizes and e.mem_read(OLD, 8) == words(3, 111)
                if mode == 'zero-id':
                    assert read_word(e, CONTROL + 4) == 2 and e.mem_read(OLD, 8) == words(11, 0)
                if mode == 'redirect':
                    assert not pending and read_word(e, OLD) == 11 and read_word(e, REDIRECT + 4) == 111
                if mode == 'live':
                    assert sizes == [64] and control == words(12, 1, 11, HEAP)
        return dict(final=dict(control=control.hex(), memory=digest(e.mem_read(OLD, END - OLD)),
                               faults=faults, sizes=sizes, freed=freed), accesses=trace)

    def compare(self, variants):
        cases = [(INSERT, mode) for mode in ('nested', 'failure')] + [(GROW, 'normal')]
        if self.function == INSERT:
            cases.extend((INSERT, mode) for mode in ('duplicate', 'zero-id', 'overflow', 'redirect', 'bad-storage'))
        else:
            cases.extend((GROW, mode) for mode in ('empty', 'negative', 'live', 'bad-storage'))
        results = []
        for operation, mode in cases:
            case = row(f'{operation:#x}-{mode}', self.observe(None, operation, mode),
                       {role: self.observe(code, operation, mode) for role, code in variants.items()})
            if mode == 'nested':
                assert not case['comparisons']['negative']['final_equal']
            results.append(case)
        return results
