"""Compare kind 1 parameter copying and the owning primitive dispatcher."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, MALLOC, OriginalImage, digest, execute, read_word, row, words

COPY, CALLER, CHAIN, ALLOC = 0x4604D0, 0x45FE30, 0x4606D0, 0x45F4A0
TABLE, PAGE, END = 0x51FE30, 0x710000, 0x714000
ROOTS, RECORD, OUTPUT, PARAM = PAGE, PAGE + 128, PAGE + 256, PAGE + 384
VERTICES, PACKED, PAIRS, IDS, NODE = PAGE + 512, PAGE + 640, PAGE + 768, PAGE + 896, PAGE + 1024
DEST, OTHER, HEAP, STEP = PAGE + 1152, PAGE + 1280, PAGE + 4096, 512
CALLS = {'_Gfx_AllocBytes': ALLOC, '_Gfx_CopyParameterChainSlots': CHAIN}


class KindOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, COPY, 499, 'd4a250ace5f8c1f10ef520493ec1a902f03945be271f0957306fcf4b345794c6',
                         CALLER, 0x45FF43, 464, '74d44ea963399ebd982226034a2a189aed81db2f1edeeb5229f40aa53ccf56e6')
        assert self.image[TABLE - BASE:TABLE - BASE + 16] == bytes(16)

    def observe(self, code, mode, caller=False):
        source = {'null': 0, 'short': END - 12}.get(mode, PARAM)
        destination = {'bad-out': END, 'alias': PARAM + 8}.get(mode, DEST)
        args = (OUTPUT, 8) if caller else (source, destination)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(HEAP, b'\xa5' * (END - HEAP))
        e.mem_write(TABLE, words(9, 0, 9, ROOTS))
        e.mem_write(ROOTS + 32, words(RECORD))
        e.mem_write(RECORD + 52, words(1, PARAM))
        mask = mode if isinstance(mode, int) else (7 if mode == 'late-ids' else 15)
        count = {'negative': -1, 'empty': 0, 'huge': 0x40000000, 'wrap': 1}.get(mode, 2)
        vertex_count = {'negative-vertices': -2, 'no-vertices': 0}.get(mode, 2)
        e.mem_write(PARAM, words(vertex_count, VERTICES if mask & 1 else 0, 1, count,
                                 PACKED if mask & 2 else 0, PAIRS if mask & 4 else 0, 2,
                                 IDS if mask & 8 else 0, NODE if mode == 'chain' else 0))
        e.mem_write(VERTICES, words(1, 2, 3, 4, 5, 6))
        e.mem_write(PACKED, words(2, 11, 12, 1, 13))
        if mode == 'wrap':
            e.mem_write(PACKED, words(0xffffffff))
        if mode == 'huge':
            e.mem_write(PARAM + 16, words(0))
        e.mem_write(PAIRS, words(10, 20, 30, 40, 50, 60))
        e.mem_write(IDS, words(27, 42))
        e.mem_write(NODE, words(12, 0x12345678, 0))
        e.mem_write(OTHER, words(81, 82, 83, 84, 85, 86))
        sizes, trace = [], []
        changed = False

        def access(uc, kind, address, size, value, op):
            nonlocal changed
            if not (PAGE <= address < END or TABLE <= address < TABLE + 16):
                return
            if mode == 'later-count' and address == HEAP + 3 * STEP + 4 and op == 'write':
                uc.mem_write(PARAM + 12, words(5))
                changed = True
            if mode == 'redirect-output' and address == HEAP + 3 * STEP and op == 'write':
                uc.mem_write(DEST, words(OTHER))
                uc.mem_write(OTHER + 20, words(OTHER + 64))
                changed = True
            if mode == 'redirect-pairs' and address == HEAP + 3 * STEP and op == 'write':
                uc.mem_write(PARAM + 20, words(OTHER))
                changed = True
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

        def helper(uc, address, size, data):
            nonlocal changed
            sp = uc.reg_read(UC_X86_REG_ESP) + 4
            arg = read_word(uc, sp)
            if address == CHAIN:
                trace.append(('chain', arg, read_word(uc, sp + 4)))
            elif address == ALLOC:
                trace.append(('allocate', arg))
            else:
                index = len(sizes)
                result = 0 if mode == f'failure-{index}' else HEAP + index * STEP
                if mode == 'live-count' and index == 3:
                    uc.mem_write(PARAM + 12, words(4))
                    changed = True
                if mode in ('live-ids', 'late-ids') and index == 4:
                    uc.mem_write(PARAM + 28, words(OTHER))
                    changed = True
                if mode == 'short-pairs' and index == 3:
                    result = END - 4
                if mode == 'short-vertex' and index == 1:
                    result = END - 8
                if mode == 'overlap' and not index:
                    result = PARAM
                sizes.append(arg)
                trace.append(('malloc', arg, result))
                uc.reg_write(UC_X86_REG_EAX, result)

        e.mem_write(MALLOC, b'\xc3')
        for addr in (CHAIN, ALLOC, MALLOC):
            e.hook_add(UC_HOOK_CODE, helper, begin=addr, end=addr)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        entry = CALLER if caller else COPY if code is None else CANDIDATE
        faults = execute(e, entry, args)
        if code is None:
            if str(mode).startswith('failure-') or mode in ('short', 'bad-out', 'short-pairs', 'short-vertex', 'huge'):
                assert len(faults) == 1
            else:
                assert not faults
                if mode == 15:
                    assert sizes == [36, 24, 20, 24, 8]
                    for i, (address, size) in enumerate(((VERTICES, 24), (PACKED, 20), (PAIRS, 24), (IDS, 8)), 1):
                        assert e.mem_read(HEAP + i * STEP, size) == e.mem_read(address, size)
                    if caller:
                        assert e.mem_read(OUTPUT + 16, 28) == words(HEAP, HEAP + STEP, 0, HEAP + 2 * STEP,
                                                                  HEAP + 3 * STEP, 0, HEAP + 4 * STEP)
                if mode == 4:
                    assert read_word(e, HEAP + 20) == PAIRS and e.mem_read(HEAP + STEP, 8) == bytes(8)
                if mode == 'live-count':
                    assert changed and sizes == [36, 24, 20, 24, 8]
                    assert e.mem_read(HEAP + 3 * STEP, 12) == words(10, 20, 0xa5a5a5a5)
                if mode == 'redirect-pairs':
                    assert changed and e.mem_read(HEAP + 3 * STEP, 8) == words(10, 82)
                if mode == 'later-count':
                    assert changed and e.mem_read(HEAP + 3 * STEP, 12) == words(10, 20, 0xa5a5a5a5)
                if mode == 'redirect-output':
                    assert changed and e.mem_read(HEAP + 3 * STEP, 8) == words(10, 0xa5a5a5a5)
                    assert read_word(e, OTHER + 68) == 20 and read_word(e, OTHER + 28) == HEAP + 4 * STEP
                if mode == 'late-ids':
                    assert changed and e.mem_read(HEAP + 4 * STEP, 8) == bytes(8)
                if mode == 'live-ids':
                    assert changed and e.mem_read(HEAP + 4 * STEP, 8) == words(81, 82)
        return dict(final=dict(faults=faults, sizes=sizes, memory=digest(e.mem_read(PAGE, END - PAGE))),
                    accesses=trace)

    def compare(self, variants):
        modes = [*range(16), 'null', 'bad-out', 'short', 'empty', 'negative', 'wrap', 'huge',
                 'no-vertices', 'negative-vertices', 'short-vertex', 'short-pairs', 'alias', 'overlap',
                 'chain', 'live-count', 'live-ids', 'late-ids', 'redirect-pairs', 'later-count', 'redirect-output',
                 *(f'failure-{i}' for i in range(5))]
        cases = []
        for caller in (False, True):
            for mode in ([15, 7, 0, 'live-count', 'redirect-pairs', 'chain'] if caller else modes):
                case = row(f'caller-{caller}-{mode}', self.observe(None, mode, caller),
                           {name: self.observe(code, mode, caller) for name, code in variants.items()})
                if mode == 7:
                    assert not case['comparisons']['negative']['final_equal']
                if mode in ('live-count', 'later-count'):
                    assert not case['comparisons']['cached']['final_equal']
                cases.append(case)
        return cases
