"""Compare named primitive registration, removal and packet copying with IGN_WIN.EXE."""

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, STACK, STOP, OriginalImage, digest, execute, read_word, row, words

PACKET, REMOVE, NAMED, TICK = 0x460D70, 0x463860, 0x460DE0, 0x460AF0
DEFAULT, DESCRIPTOR, STEM, TEMPLATE = 0x460CB0, 0x460CF0, 0x460BE0, 0x51AAE0
MALLOC, FREE, SHRINK, LOOKUP = 0x469400, 0x4693B0, 0x463A20, 0x460C80
PAIR, TABLE, PRIMITIVES = 0x520370, 0x5203B8, 0x51FE98
PAGE, END = 0x710000, 0x715000
SLOTS, OTHER, STOP_LIST, PAIRS = PAGE, PAGE + 64, PAGE + 128, PAGE + 256
INPUT, OLD, FIRST = PAGE + 512, PAGE + 640, PAGE + 768
NAME, OLD_NAME, STREAM, OUT = PAGE + 896, PAGE + 928, PAGE + 960, PAGE + 1088
HEAP, BLOCK = PAGE + 4096, 4096

BODIES = {
    DEFAULT: (63, 'ef96a009d4d0712c51b2182f11f1362a91b2468cdaec508fc184711c0871454c'),
    DESCRIPTOR: (117, '498d99d48f63f8e40f27eba0382812260e143601c2f30ad469a3a9092c81639e'),
    STEM: (154, '55ffabe6f09ea67077d2be63d53cb4502bd681283d2fe7bd1cd1b945369f8783'),
    PACKET: (102, '00bb378c4165dcd07357af41cd9e94b0e1d3c849b15a29b1daae1589aa96cba1'),
    REMOVE: (226, '2eaaf32eae7665f34a1fa4be8b57a9496d5276f8ffb932c1ec8d0e83ddee7922'),
    NAMED: (419, 'fdff044c6897fa75554edde628d92840899d25f9d31c864a79936f31f1eb1260'),
    TICK: (82, 'c9134006d67acc3b8e8aa9f0cef805c34899096248b641418940b8790e5c6e7f'),
}
CALLERS = {DEFAULT: (DESCRIPTOR, 0x460D59), DESCRIPTOR: (STEM, 0x460C64),
           PACKET: (NAMED, 0x460F6D), REMOVE: (NAMED, 0x460E42), NAMED: (TICK, 0x460B27)}
CALLS = {
    DEFAULT: {'_Gfx_CopyAllocatedString': 0x460480, '_Gfx_CopyPrimitiveParameters': PACKET},
    DESCRIPTOR: {'_Gfx_CopyAllocatedString': 0x460480, '_Gfx_CopyPrimitiveParameters': PACKET,
                 '_Gfx_CopyNamedPrimitiveDefault': DEFAULT},
    PACKET: {'_Gfx_AllocBytes': 0x45F4A0},
    REMOVE: {'_Gfx_ShrinkNamePairs': SHRINK},
    NAMED: {'_Gfx_GrowPointerTable': 0x45F560, '_Gfx_HashResourceName': 0x463790,
            '_Gfx_RemoveNamePair': REMOVE, '_Gfx_FreeBytes': 0x45F8B0, '_Gfx_AllocBytes': 0x45F4A0,
            '_Gfx_CopyAllocatedString': 0x460480, '_Gfx_InsertNamePair': 0x463950,
            '_Gfx_CopyPrimitiveParameters': PACKET},
}
DATA = {DEFAULT: {'_g_nativeNamedPrimitiveDefault': TEMPLATE},
        DESCRIPTOR: {'_g_nativeNamedControl': TABLE},
        NAMED: {'_g_nativeNamedControl': TABLE, '_g_nativeNamedPairStorage': PAIR}}
ARG_COUNTS = {DEFAULT: 1, DESCRIPTOR: 2, STEM: 2,
              0x45F560: 1, 0x463790: 1, REMOVE: 3, 0x45F8B0: 1, 0x45F4A0: 1,
              0x460480: 2, 0x463950: 3, PACKET: 2, SHRINK: 1, NAMED: 2}


class NamedOracle(OriginalImage):
    def __init__(self, root, function):
        caller, site = CALLERS[function]
        super().__init__(root, function, *BODIES[function], caller, site, *BODIES[caller])
        self.function = function
        assert self.image[TEMPLATE - BASE:TEMPLATE - BASE + 77] == bytes(77)
        for address in (TABLE, PAIR, PRIMITIVES):
            assert self.image[address - BASE:address - BASE + 16] == bytes(16)

    def setup(self, args, code, caller=False):
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(HEAP, b'\xa5' * (END - HEAP))
        e.mem_write(STREAM, words(12, 0x11223344, 0xfff, 0))
        return e

    def observe(self, e, operation, args, code, mode):
        trace, sizes, freed = [], [], []
        entry = CANDIDATE if operation == self.function and code is not None else operation
        redirected = False
        cursor_reads = 0

        def access(uc, kind, address, size, value, op):
            nonlocal cursor_reads
            if not (PAGE <= address < END or TEMPLATE <= address < TEMPLATE + 77 or
                    any(a <= address < a + 16 for a in (TABLE, PAIR, PRIMITIVES))):
                return
            if op == 'read' and address == TABLE and mode == 'live-cursor':
                cursor_reads += 1
                if cursor_reads == 2:
                    uc.mem_write(TABLE, words(2))
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

        def call(uc, address, size, data):
            nonlocal redirected
            sp = uc.reg_read(UC_X86_REG_ESP) + 4
            arg = read_word(uc, sp)
            if address == FREE:
                freed.append(arg)
                trace.append(('free', arg))
                if mode == 'redirect-free' and len(freed) == 2:
                    uc.mem_write(TABLE + 12, words(OTHER))
                    redirected = True
            elif address == MALLOC:
                reply = HEAP + len(sizes) * BLOCK
                if mode == 'failure' or mode == f'failure-{len(sizes)}':
                    reply = 0
                elif mode == 'overlap':
                    reply = STREAM + 1
                elif mode == 'short':
                    reply = END - 5
                elif mode == 'changed':
                    uc.mem_write(STREAM + 4, b'CHNG')
                elif mode == 'redirect-alloc' and not sizes:
                    uc.mem_write(TABLE + 12, words(OTHER))
                    redirected = True
                assert not HEAP <= reply < END or mode == 'short' or reply + arg <= END
                sizes.append(arg)
                trace.append(('malloc', arg, reply))
                uc.reg_write(UC_X86_REG_EAX, reply)
            else:
                target = self.function if address == CANDIDATE else address
                trace.append(('call', target, *(read_word(uc, sp + i * 4) for i in range(ARG_COUNTS[target]))))

        for address in (MALLOC, FREE):
            e.mem_write(address, b'\xc3')
        for address in (*ARG_COUNTS, MALLOC, FREE, CANDIDATE):
            e.hook_add(UC_HOOK_CODE, call, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        faults = execute(e, entry, args)
        assert redirected == (mode in ('redirect-free', 'redirect-alloc'))
        result = None if faults or operation in (REMOVE, TICK, STEM, DESCRIPTOR) else e.reg_read(UC_X86_REG_EAX)
        lookup = None
        if mode in ('delete', 'tick'):
            # Ask the original lookup whether the colliding Q is still reachable.
            e.mem_write(STACK, words(STOP, OLD_NAME + 2))
            e.reg_write(UC_X86_REG_ESP, STACK)
            assert not execute(e, LOOKUP, (OLD_NAME + 2,))
            lookup = e.reg_read(UC_X86_REG_EAX)
        # Compress the 1,000-slot clear trace while retaining order in the comparison.
        if len(trace) > 1000:
            trace = [('events', len(trace), digest(repr(trace).encode()))]
        return dict(final=dict(result=result, faults=faults, sizes=sizes, freed=freed, lookup=lookup,
                               memory=digest(e.mem_read(PAGE, END - PAGE)),
                               table=e.mem_read(TABLE, 16).hex(), pairs=e.mem_read(PAIR, 16).hex()),
                    accesses=trace)

    def packet(self, code, mode):
        source = {'null': 0, 'bad-input': END, 'missing-end': END - 4}.get(mode, STREAM)
        destination = {'bad-output': END, 'alias': STREAM}.get(mode, OUT)
        args = source, destination
        e = self.setup(args, code)
        e.mem_write(OUT, words(0xabcdef01))
        if mode == 'missing-end':
            e.mem_write(source, words(4))
        elif mode == 'mixed':
            e.mem_write(source, words(5) + b'X' + words(7) + b'XYZ' + words(0))
        elif mode == 'invalid-next':
            e.mem_write(source, words(4, 31))
        elif isinstance(mode, int):
            e.mem_write(source, bytes(40))
            e.mem_write(source, words(mode))
        result = self.observe(e, PACKET, args, code, mode)
        if code is None:
            final = result['final']
            if mode in ('bad-output', 'bad-input', 'failure', 'short', 'missing-end'):
                assert len(final['faults']) == 1
            elif mode in ('null', 'invalid-next') or isinstance(mode, int) and mode > 30:
                expected = {'null': 1, 'invalid-next': 31}.get(mode, mode)
                assert not final['sizes'] and final['result'] == expected and not read_word(e, OUT)
            else:
                length = mode + 4 if isinstance(mode, int) else 16
                assert final['result'] == length and final['sizes'] == [length]
                if mode == 'overlap':
                    assert e.mem_read(STREAM + 1, length) == b'\x0c' * length
                else:
                    assert e.mem_read(HEAP, length) == e.mem_read(STREAM, length)
        return result

    def remove(self, code, mode):
        capacity = {'shrink': 32, 'failure': 32, 'shrink-miss': 32, 'threshold': 32,
                    'negative': 0xffffffff, 'overflow': 32}.get(mode, 16)
        count = {'threshold': 4, 'overflow': 0x50000000, 'underflow': 0}.get(mode, 3)
        key, resource = 2, 11
        entries = {2: (2, 11), 3: (18, 12), 4: (4, 13)}
        if mode == 'straight':
            entries = {2: (2, 11), 3: (1, 12), 4: (3, 13)}
        elif mode == 'backward':
            entries = {2: (2, 11), 3: (1, 12), 4: (17, 13)}
        elif mode == 'wrapped':
            key = 15
            entries = {15: (15, 11), 0: (14, 12), 1: (1, 13)}
        elif mode == 'probe':
            key = 15
            entries = {15: (15, 12), 0: (31, 11), 1: (47, 13)}
        elif mode == 'wrong-key':
            key = 34
        elif mode == 'negative-id':
            resource = 0xffffffff
            entries[2] = (2, resource)
        elif mode == 'sentinel':
            resource = 0
        elif mode in ('shrink-miss', 'threshold', 'overflow', 'miss'):
            resource = 99
        elif mode == 'empty':
            key = 6
        elif isinstance(mode, tuple):
            # Every gap and possible home for its successor in a 16-entry table.
            key, home = mode
            entries = {key: (key, 11), (key + 1) & 15: (home, 12)}
            count = 2
        args = key, resource, PAIR
        e = self.setup(args, code)
        base = END if mode == 'bad-storage' else PAIRS
        e.mem_write(PAIR, words(capacity, count, 31 if capacity == 32 else 15, base))
        for index, pair in entries.items():
            e.mem_write(PAIRS + index * 8, words(*pair))
        result = self.observe(e, REMOVE, args, code, mode)
        if code is None:
            final = result['final']
            if mode in ('bad-storage', 'failure'):
                assert len(final['faults']) == 1
            else:
                assert not final['faults'], (mode, final)
                if mode in ('shrink', 'shrink-miss', 'overflow'):
                    assert final['sizes'] == [128] and final['freed'] == [PAIRS]
                    assert read_word(e, PAIR) == 16
                else:
                    assert not final['sizes']
                if mode in ('wrong-key', 'equal'):
                    assert e.mem_read(PAIRS + 16, 16) == words(0, 0, 18, 12)
                if mode == 'straight':
                    assert e.mem_read(PAIRS + 16, 24) == words(1, 12, 0, 0, 3, 13)
                if mode == 'backward':
                    assert e.mem_read(PAIRS + 16, 24) == words(17, 13, 1, 12, 0, 0)
                if mode == 'wrapped':
                    assert e.mem_read(PAIRS + 120, 8) == words(14, 12)
                if isinstance(mode, tuple):
                    assert read_word(e, PAIR + 4) == 1
                    moved = home < key if key < 15 else 0 < home < key
                    assert read_word(e, PAIRS + key * 8 + 4) == (12 if moved else 0)
        return result

    def registration(self, code, mode):
        deleting = mode in ('tick', 'delete', 'absent', 'redirect-free', 'zero-delete', 'negative-delete')
        descriptor = 0 if deleting else INPUT
        resource = {'auto': 0, 'live-cursor': 0, 'grow': 0, 'zero-cursor': 0, 'zero-delete': 0, 'negative-delete': -1,
                    'negative': -1, 'past-end': 5, 'tick': 1, 'scan-end': 0}.get(mode, 2)
        if mode == 'self':
            descriptor = OLD
        operation = TICK if mode == 'tick' else NAMED
        args = (0,) if mode == 'tick' else (descriptor, resource)
        e = self.setup(args, code, operation != self.function)
        cursor = {'auto': 1, 'grow': 5, 'zero-cursor': 0, 'scan-end': 3}.get(mode, 4)
        live = mode in ('delete', 'tick', 'replace', 'redirect-free', 'self', 'missing-name')
        e.mem_write(PRIMITIVES + 12, words(STOP_LIST))
        e.mem_write(STOP_LIST, words(0, 0, 1))
        e.mem_write(TABLE, words(cursor, 0, 5, SLOTS))
        e.mem_write(PAIR, words(16, int(live) + 1, 15, PAIRS))
        e.mem_write(PAIRS + 8, words(65, resource if live else 0, 81, 7))
        e.mem_write(NAME, b'B\0')
        e.mem_write(OLD_NAME, b'A\0Q\0')
        e.mem_write(FIRST, words(0, 4, 0))
        e.mem_write(OLD, words(0 if mode == 'missing-name' else OLD_NAME, 1, 1))
        e.mem_write(OLD + 33, words(STREAM + 12))
        e.mem_write(OTHER + 8, words(OLD))
        if live:
            e.mem_write(SLOTS + resource * 4, words(OLD))
        if mode == 'tick':
            e.mem_write(SLOTS, words(FIRST))
        if mode == 'auto':
            e.mem_write(SLOTS + 8, words(OLD, FIRST))
        if mode == 'scan-end':
            e.mem_write(SLOTS + 16, words(FIRST))
        e.mem_write(INPUT, bytes(range(77)))
        e.mem_write(INPUT, words(0 if mode == 'null-name' else NAME))
        e.mem_write(INPUT + 33, words(0 if mode == 'null-packet' else STREAM))
        if mode == 'invalid':
            e.mem_write(STREAM, words(31))
        result = self.observe(e, operation, args, code, mode)
        if code is None:
            final = result['final']
            if mode in ('null-name', 'missing-name', 'failure-0', 'failure-1', 'failure-2'):
                assert len(final['faults']) == 1 and final['faults'][0][1] == 0
                return result
            assert not final['faults']
            if mode in ('tick', 'delete'):
                assert final['lookup'] == 0
                assert final['freed'] == [OLD_NAME, STREAM + 12, OLD]
                assert not read_word(e, SLOTS + resource * 4) and read_word(e, TABLE) == resource
                assert e.mem_read(PAIRS + 8, 16) == words(0, 0, 81, 7)
            if mode == 'replace':
                assert final['freed'] == [OLD_NAME, STREAM + 12] and final['sizes'] == [2, 16]
            if mode == 'insert':
                assert final['sizes'] == [77, 2, 16] and final['result'] == 2
                assert e.mem_read(HEAP + 37, 40) == bytes(range(37, 77))
                assert e.mem_read(HEAP + 2 * BLOCK, 16) == e.mem_read(STREAM, 16)
            if mode == 'live-cursor':
                assert final['result'] == 2 and read_word(e, TABLE) == 3
            if mode in ('auto', 'scan-end', 'grow', 'zero-cursor'):
                assert final['result'] == cursor
                assert read_word(e, TABLE) == (4 if mode == 'auto' else 5 if mode == 'scan-end' else cursor + 1)
                if mode == 'grow':
                    assert read_word(e, TABLE + 8) == 1005 and final['sizes'][0] == 4020
        return result

    def copy(self, code, mode):
        operation = self.function
        if mode == 'caller':
            operation = CALLERS[self.function][0]
        resource = {'negative': -1, 'zero': 0, 'missing': 2, 'past-end': 3, 'caller': 0}.get(mode, 1)
        output = {'self': INPUT, 'partial-overlap': INPUT + 64, 'bad-output': END - 20}.get(mode, OUT)
        args = {DEFAULT: (output,), DESCRIPTOR: (output, resource), STEM: (output, OLD_NAME)}[operation]
        e = self.setup(args, code, operation != self.function)
        e.mem_write(TABLE, words(1, 0, 3, END if mode == 'bad-table' else SLOTS))
        e.mem_write(SLOTS, words(FIRST, INPUT, FIRST if operation == STEM else 0))
        e.mem_write(FIRST, words(NAME + 8))
        e.mem_write(NAME, b'A\0')
        e.mem_write(OLD_NAME, b'A.bmp\0')
        e.mem_write(NAME + 8, b'other\0')
        for source, tag in ((INPUT, 0x51), (TEMPLATE, 0x92)):
            e.mem_write(source, bytes([tag]) * 77)
            e.mem_write(source, words(0 if mode == 'null-name' else NAME))
            e.mem_write(source + 33, words(0 if mode == 'null-packet' else STREAM))
        if mode == 'invalid':
            e.mem_write(STREAM, words(31))
        result = self.observe(e, operation, args, code, mode)
        if code is None:
            final = result['final']
            if mode in ('failure-0', 'failure-1', 'bad-output', 'bad-table'):
                assert len(final['faults']) == 1
            else:
                assert not final['faults']
                default = self.function == DEFAULT or mode in ('negative', 'zero', 'missing', 'past-end')
                tail = bytes([0x92 if default else 0x51]) * 32
                if mode == 'partial-overlap':
                    tail = tail[:19] + words(NAME) + tail[:9]
                assert e.mem_read(output + 45, 32) == tail
                name = 0 if mode == 'null-name' else HEAP
                packet = 0 if mode in ('invalid', 'null-packet') else HEAP + (BLOCK if name else 0)
                assert e.mem_read(output + 37, 8) == words(name, packet)
                if operation == DEFAULT:
                    assert final['result'] == name
        return result

    def compare(self, variants):
        tests = []
        if self.function in (DEFAULT, DESCRIPTOR):
            modes = ['normal', 'caller', 'null-name', 'null-packet', 'invalid', 'bad-output',
                     'failure-0', 'failure-1', 'changed']
            if self.function == DESCRIPTOR:
                modes.extend(['zero', 'negative', 'missing', 'past-end', 'bad-table', 'self', 'partial-overlap'])
            tests.extend((self.copy, mode) for mode in modes)
            registrations = []
        elif self.function == PACKET:
            modes = [*range(32), 0x80000000, 0xffffffff, 'mixed', 'null', 'missing-end', 'invalid-next',
                     'bad-input', 'bad-output', 'alias', 'short', 'overlap', 'changed', 'failure']
            tests.extend((self.packet, mode) for mode in modes)
            registrations = ['insert', 'null-packet', 'invalid']
        elif self.function == REMOVE:
            modes = ['equal', 'straight', 'backward', 'wrapped', 'probe', 'miss', 'empty', 'wrong-key',
                     'negative-id', 'sentinel', 'shrink', 'failure', 'shrink-miss', 'threshold', 'underflow',
                     'negative', 'overflow', 'bad-storage']
            modes.extend((gap, home) for gap in range(16) for home in range(16))
            tests.extend((self.remove, mode) for mode in modes)
            registrations = ['delete', 'redirect-free']
        else:
            registrations = ['insert', 'replace', 'delete', 'tick', 'absent', 'negative', 'negative-delete',
                             'zero-delete', 'past-end', 'auto', 'live-cursor', 'scan-end', 'grow', 'zero-cursor', 'self',
                             'failure-0', 'failure-1', 'failure-2', 'redirect-free', 'redirect-alloc',
                             'invalid', 'null-packet', 'null-name', 'missing-name']
        tests.extend((self.registration, mode) for mode in registrations)
        results = []
        for test, mode in tests:
            case = row(f'{test.__name__}-{mode}', test(None, mode),
                       {role: test(body, mode) for role, body in variants.items()})
            caller_case = {PACKET: 'insert', REMOVE: 'delete', NAMED: 'tick'}
            if mode == 'caller' or test == self.registration and mode == caller_case[self.function]:
                assert not case['comparisons']['negative']['final_equal']
            results.append(case)
        return results
