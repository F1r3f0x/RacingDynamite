"""Compare the parameter chain, including the sparse slots beyond caller allocations."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import CANDIDATE, MALLOC, OriginalImage, digest, execute, read_word, row, words

CHAIN, ALLOC = 0x4606D0, 0x45F4A0
KIND3, KIND4 = 0x4603E0, 0x460430
CALLERS = {
    KIND3: (0x460410, 74, '9a3cdf100e1bb74056b9267c000ee4eed4f42515d87f8ddd64522c35c8b1c111'),
    KIND4: (0x460461, 75, '323b16b349020e159a07f9b56e2121339042eec2e58f33fc3cc7b2b790c445ed'),
}
PAGE, END = 0x710000, 0x712000
SOURCE, NEXT, DEST, PARENT = PAGE + 17, PAGE + 96, PAGE + 193, PAGE + 288
HEAP = PAGE + 512


class ChainOracle(OriginalImage):
    def __init__(self, root, caller=KIND3):
        self.root, self.caller = root, caller
        super().__init__(root, CHAIN, 78, 'b985108529fd9e142d6904b21a9e3a9ec4852845c521088c499377842ae883f5',
                         caller, *CALLERS[caller])

    def observe(self, code, mode, caller=False, seed=0x76543210):
        source = {'null': 0, 'bad-node': END, 'bad-link': END - 8}.get(mode, SOURCE)
        length = {'zero': 0, 'negative': 0xfffffffd, 'bad-link': 4}.get(mode, 15)
        if isinstance(mode, int):
            length = mode
        link = NEXT if mode in ('two', 'fail-second', 'short-slots') else 0
        destination = {'bad-slot': END, 'short-slots': END - 8, 'alias': SOURCE}.get(mode, DEST)
        args = (PARENT if caller else source, destination)
        e = self.mapped(args, code, caller)
        e.reg_write(UC_X86_REG_EAX, seed)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(PAGE, b'\xa5' * (END - PAGE))
        e.mem_write(SOURCE, words(length, 0x11223344, link) + b'ABC')
        e.mem_write(NEXT, words(13, 0x55667788, 0) + b'Z')
        if mode == 'bad-link':
            e.mem_write(END - 8, words(length))
        offset = 32 if self.caller == KIND3 else 41
        e.mem_write(PARENT + offset, words(source))
        trace, requests, replies = [], [], []

        def access(uc, kind, address, size, value, op):
            if PAGE <= address < END:
                if op == 'read':
                    value = int.from_bytes(uc.mem_read(address, size), 'little')
                trace.append((op, address, size, value))

        def allocate(uc, address, size, data):
            requested = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
            if address == ALLOC:
                requests.append(requested)
                trace.append(('allocate', requested))
                return
            reply = HEAP + 256 * len(replies)
            if mode == 'failure' or (mode == 'fail-second' and len(replies) == 1):
                reply = 0
            if mode == 'overlap':
                reply = SOURCE + 1
            if mode == 'short':
                reply = END - 5
            if mode == 'redirect' and not replies:
                uc.mem_write(SOURCE, words(2, 0, NEXT))
            if mode == 'guard' and not replies:
                reply = END - requested
            trace.append(('malloc', requested, reply))
            replies.append(reply)
            uc.reg_write(UC_X86_REG_EAX, reply)

        e.mem_write(MALLOC, b'\xc3')
        for address in (ALLOC, MALLOC):
            e.hook_add(UC_HOOK_CODE, allocate, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        entry = self.caller if caller else CANDIDATE if code is not None else CHAIN
        faults = execute(e, entry, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            if mode in ('bad-node', 'bad-link', 'bad-slot', 'short-slots', 'failure',
                        'fail-second', 'short', 'guard', 'overlap'):
                assert len(faults) == 1
                if mode == 'guard':
                    assert faults[0][1:] == (END + 4, 4)
            elif caller:
                assert not faults and read_word(e, DEST) == HEAP and requests[0] == offset + 4
                if mode == 'null':
                    assert not read_word(e, HEAP + offset)
                else:
                    assert read_word(e, HEAP + offset) == HEAP + 256
                    assert read_word(e, HEAP + offset + 4) == 0xa5a5a5a5
                    if mode == 'two':
                        assert read_word(e, HEAP + offset + 8) == HEAP + 512
                        assert read_word(e, HEAP + offset + 16) == 0
                    else:
                        assert read_word(e, HEAP + offset + 8) == 0
            else:
                assert not faults
                if mode == 'null':
                    assert result == seed and not requests and not read_word(e, DEST)
                elif mode in ('zero', 'negative'):
                    assert result == (0 if length == 0 else HEAP)
                    assert requests == [length] and e.mem_read(HEAP, 16) == b'\xa5' * 16
                else:
                    assert e.mem_read(HEAP, length) == e.mem_read(SOURCE, length)
                    if mode in ('two', 'redirect'):
                        assert requests == [15, 13] and result == HEAP + 256 + ord('Z')
                        assert e.mem_read(DEST, 20) == words(HEAP, 0xa5a5a5a5, HEAP + 256, 0xa5a5a5a5, 0)
                    else:
                        assert result == HEAP + e.mem_read(HEAP + length - 1, 1)[0]
                        assert not read_word(e, destination + 8)
        return dict(final=dict(eax=result, faults=faults, allocations=requests, replies=replies,
                               memory=digest(e.mem_read(PAGE, END - PAGE))), accesses=trace)

    def compare(self, variants):
        results = []
        modes = [*range(1, 33), 'two', 'redirect', 'alias', 'overlap', 'zero', 'negative',
                 'failure', 'fail-second', 'bad-node', 'bad-slot', 'bad-link', 'short-slots', 'short']
        for mode, seed in [(m, 0x76543210) for m in modes] + [('null', 0x12345678), ('null', 0xfedcba98)]:
            results.append(row(f'direct-{mode}-{seed:x}', self.observe(None, mode, seed=seed),
                               {k: self.observe(v, mode, seed=seed) for k, v in variants.items()}))
        for caller in (self, ChainOracle(self.root, KIND4)):
            for mode in ('null', 'single', 'two', 'guard'):
                case = row(f'{caller.caller:#x}-{mode}', caller.observe(None, mode, True),
                           {k: caller.observe(v, mode, True) for k, v in variants.items()})
                if mode == 'null':
                    assert not case['comparisons']['negative']['final_equal']
                if mode == 'two':
                    assert not case['comparisons']['packed']['final_equal']
                results.append(case)
        return results
