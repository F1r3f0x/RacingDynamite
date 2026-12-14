"""Compare secondary slot operations and mesh placement against the Windows image."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

RECORD, TRANSFORM, FORMAT = 0x45f7b0, 0x461d60, 0x461ba0
RECORD_SHA = 'e2bc725199e7c67bfa58483239fba8d777b8db55951726a1190e3f7933bfe4c2'
TRANSFORM_SHA = '3081c6abc6f98efbf906221ab5f22054be6d6abe6680c30a399358743cd7974c'
FORMAT_SHA = 'b259d73e975a4599d92e6416373a57ea1c0f548dfece856c744468bd0b87904c'
GROW, FREE, ALLOC, STORE = 0x45f560, 0x45f8b0, 0x45f4a0, 0x45f8d0
CONTROL, DEFAULT, COPY, APPEND, READ = 0x520360, 0x51fbc8, 0x45f690, 0x4636b0, 0x462440
ARENA, SLOTS, OTHER, OLD, NEW, END = 0x710000, 0x710100, 0x710200, 0x710300, 0x710400, 0x711000
LISTS, COUNTS, IDS, POSITION, OFFSET, OUTPUT = (ARENA + x for x in (0x500, 0x520, 0x540, 0x580, 0x5a0, 0x600))


def watch(e, trace):
    def access(uc, kind, address, size, value, op):
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, size), 'little')
        trace.append((op, address, size, value & ((1 << (8 * size)) - 1)))

    for base, length in ((CONTROL, 16), (DEFAULT, 44), (ARENA, END - ARENA)):
        e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=base, end=base + length - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=base, end=base + length - 1)


def finish(uc, sp, result):
    uc.reg_write(UC_X86_REG_EAX, result)
    uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
    uc.reg_write(UC_X86_REG_ESP, sp + 4)


def compare_cases(oracle, variants, cases):
    return [row('-'.join(map(str, args)), oracle.observe(None, *args),
                {key: oracle.observe(code, *args) for key, code in variants.items()})
            for args in cases]


class RecordOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, RECORD, 245, RECORD_SHA, TRANSFORM, 0x461de0, 312, TRANSFORM_SHA)
        self.targets = dict(_Gfx_GrowPointerTable=GROW, _Gfx_FreeBytes=FREE,
                            _Gfx_AllocBytes=ALLOC, _Gfx_StoreSecondaryResourceDescriptor=STORE)
        self.bindings = dict(_g_nativeSecondaryControl=CONTROL)
        for va, size in ((CONTROL, 16), (DEFAULT, 44)):
            assert self.image[va - BASE:va - BASE + size] == bytes(size)

    def observe(self, code, mode, slot=0, cursor=2):
        caller = mode == 'caller'
        descriptor = 0 if mode.startswith('free') else ARENA
        if mode == 'short':
            descriptor = END - 24
        args = (LISTS, COUNTS, POSITION, OFFSET) if caller else (descriptor, slot)
        e = self.mapped(args, code, caller)
        e.mem_map(ARENA, 4096)
        e.mem_write(ARENA, bytes(range(44)))
        e.mem_write(OLD, b'\x55' * 96)
        e.mem_write(NEW, b'\xaa' * 96)
        e.mem_write(CONTROL, words(cursor, 777, 6, SLOTS))
        e.mem_write(SLOTS, words(0, OLD, 0, OLD, OLD, 0))
        e.mem_write(OTHER, words(0, NEW, OLD, 0, 0, 0))
        if caller:
            e.mem_write(LISTS, words(0, 0, 0, IDS))
            e.mem_write(IDS, words(12, 0))
            e.mem_write(POSITION, struct.pack('<3d', 0.25, -4.5, 12.0))
            e.mem_write(OFFSET, words(8, 9, 10))
        trace, appended, grows = [], [], []

        def service(uc, pc, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a = read_word(uc, sp + 4)
            result = 0xdeadbeef
            if pc == GROW:
                grows.append(a)
                trace.append(('grow', a))
                assert len(grows) <= 2
                if mode != 'retry' or len(grows) == 2:
                    uc.mem_write(a, words(2, 777, 8, OTHER))
            elif pc == FREE:
                trace.append(('free', a))
                if mode == 'free-redirect':
                    uc.mem_write(CONTROL, words(4, 777, 6, OTHER))
            elif pc == ALLOC:
                trace.append(('allocate', a))
                result = 0 if mode == 'failed' else NEW
                if mode == 'redirect':
                    uc.mem_write(CONTROL + 12, words(OTHER))
            elif pc == STORE:
                trace.append(('store', a))
                return  # Execute the Windows copy into the selected record.
            else:
                appended.append(read_word(uc, sp + 12))
                trace.append(('append', appended[-1]))
            finish(uc, sp, result)

        watch(e, trace)
        for address in (*self.targets.values(), APPEND):
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        entry = TRANSFORM if caller else RECORD if code is None else CANDIDATE
        faults = execute(e, entry, args)
        result = None if faults or caller else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert bool(faults) == (mode in ('failed', 'short'))
            if caller:
                assert appended == [2, 0] and read_word(e, NEW + 88) == 12
            elif not faults:
                expected = slot if 0 < slot < 6 else 0
                if not slot:
                    expected = 2 if grows else cursor
                assert result == (0 if not descriptor else expected)
            if mode == 'free-redirect':
                assert ('free', OLD) in trace and read_word(e, SLOTS + 4) == OLD
                assert read_word(e, OTHER + 4) == 0 and read_word(e, CONTROL) == 1
            if mode == 'redirect':
                assert read_word(e, SLOTS + 8) == NEW and e.mem_read(OLD + 52, 44) == bytes(range(44))
            if mode == 'retry':
                assert grows == [CONTROL, CONTROL]
        return dict(final=dict(result=result, faults=faults, appended=appended,
                               table=e.mem_read(CONTROL, 16).hex(), arena=digest(e.mem_read(ARENA, 4096))),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode, i, cursor) for mode in ('set', 'free') for cursor in (1, 2, 5, 6)
                 for i in (-2147483648, -1, 0, 1, 2, 4, 5, 6, 2147483647)]
        cases += [('caller',), ('retry', 0, 7), ('free-redirect', 1, 1), ('redirect',),
                  ('failed',), ('short', 1), ('set', 0, 0), ('set', 0, 3)]
        return compare_cases(self, variants, cases)


class TransformOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, TRANSFORM, 312, TRANSFORM_SHA, FORMAT, 0x461cce, 448, FORMAT_SHA)
        self.targets = dict(_Gfx_CopySecondaryResourceDescriptor=COPY,
                            _Gfx_SecondaryResourceOpNative=RECORD, _Gfx_AppendResourceId=APPEND)
        self.bindings = {}

    def observe(self, code, mode, existing=False, count=2):
        caller = mode == 'format'
        position = {'disabled': 0, 'short-position': END - 16}.get(mode, POSITION)
        offset = {'disabled': 0, 'short-offset': END - 4, 'short-all': END}.get(mode, OFFSET)
        args = (OUTPUT, 4, ARENA, position, offset, ARENA) if caller else (LISTS, COUNTS, position, offset)
        e = self.mapped(args, code, caller)
        e.mem_map(ARENA, 4096)
        first = IDS if existing else 0
        second = END if existing else 0 if mode == 'absent' else IDS
        lists = words(11, 22, first, second, 55)
        e.mem_write(LISTS, lists)
        e.mem_write(COUNTS, words(1, 2, 0, 4, 5))
        ids = (17, 0x80000000, 17, 0xffffffff, 15)[:count]
        e.mem_write(IDS, words(*ids, 0))
        position_bytes = struct.pack('<3d', -0.125, 2048.25, -0.0)
        if mode == 'precision':
            position_bytes = struct.pack('<3d', 2**-53, -2**53, 2**-1000)
        if mode == 'bits':
            position_bytes = words(0x123, 0x7ff80000, 0, 0xfff00000, 1, 0)
        e.mem_write(POSITION, position_bytes)
        e.mem_write(OFFSET, words(0xffffffff, 2, 0x80000000))
        trace, stored, appended = [], [], []

        def service(uc, pc, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b, c = struct.unpack('<III', uc.mem_read(sp + 4, 12))
            if pc == READ:
                uc.mem_write(a, lists)
                finish(uc, sp, a)
            elif pc == COPY:
                trace.append(('copy', b))
                prefix = struct.pack('<3d', 1.0, 2.75, -0.0)
                uc.mem_write(a, prefix + words(2, -1, 0x80000001, 0x87654321, 0xfeedbeef))
                if mode == 'reload' and not stored:
                    uc.mem_write(IDS, words(99))
                    uc.mem_write(LISTS + 8, words(0, 0))
                finish(uc, sp, 0xdeadbeef)
            elif pc == RECORD:
                stored.append((b, uc.mem_read(a, 44).hex()))
                trace.append(('store', *stored[-1]))
                if mode == 'stop':
                    uc.mem_write(IDS + 4, words(0))
                finish(uc, sp, 0 if mode == 'zero' else 70 + len(stored))
            else:
                if not caller:
                    assert (a, b) == (LISTS + 8, COUNTS + 8)
                index = read_word(uc, b)
                uc.mem_write(a, words(NEW))
                uc.mem_write(NEW + 4 * index, words(c))
                uc.mem_write(b, words(index + 1))
                appended.append(c)
                trace.append(('append', index, c))
                finish(uc, sp, 0xdeadbeef)

        watch(e, trace)
        for address in (*self.targets.values(), READ):
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        entry = FORMAT if caller else TRANSFORM if code is None else CANDIDATE
        faults = execute(e, entry, args)
        result = e.reg_read(UC_X86_REG_EAX) if caller else None
        if code is None:
            assert bool(faults) == mode.startswith('short')
            if mode == 'short-all':
                assert faults[0][1] == END + (0 if existing else 4)
            if caller:
                assert result == OUTPUT and read_word(e, OUTPUT + 8) == (IDS if existing else NEW)
            if faults or mode in ('disabled', 'absent') or not count:
                assert not stored and appended == ([0] if not existing and mode != 'disabled' and not faults else [])
            else:
                n = 1 if mode == 'stop' else count
                assert len(stored) == n
                current = 99 if mode == 'reload' else 17
                if existing:
                    assert not appended and stored[0][0] == current
                    assert bytes.fromhex(stored[0][1])[24:] == words(1, 1, 1, 0x87654321, 0xfeedbeef)
                    if mode == 'format':
                        assert bytes.fromhex(stored[0][1])[:24] == struct.pack('<3d', 0.875, 2051.0, -0.0)
                else:
                    assert stored[0] == (0, (position_bytes + words(-1, 2, 0x80000000, current, 0xfeedbeef)).hex())
                    assert appended == ([0] * n if mode == 'zero' else list(range(71, 71 + n))) + [0]
        return dict(final=dict(result=result, faults=faults, stored=stored, appended=appended,
                               arena=digest(e.mem_read(ARENA, 4096))), accesses=trace)

    def compare(self, variants):
        cases = [(mode, existing, count) for existing in (False, True) for count in (0, 1, 2, 5)
                 for mode in ('format', 'disabled', 'precision', 'bits', 'zero')]
        cases += [(mode, existing) for existing in (False, True)
                  for mode in ('reload', 'stop', 'short-position', 'short-offset', 'short-all')]
        return compare_cases(self, variants, cases + [('absent',)])
