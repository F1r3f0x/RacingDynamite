"""Exercise the mesh scans with the original triangle tests and group builder."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words


ADD, GROUP, COLLECT, COUNT, BOUNDS, POINT = 0x401A50, 0x401E90, 0x402050, 0x4020E0, 0x402170, 0x402210
BODIES = {
    ADD: (1078, 'efc03a4d902daec3bea395f62ad10149f168abcac7dbe9d2addb32f03c84f494'),
    GROUP: (110, '28442adb0e8b84aa9d459f2617121a03b0ea6158ada61db81852e0acc1e07450'),
    COLLECT: (135, 'e16577d4183bdcbb81d8f1d8e249d53fc60049c8facef763b163cf943adc6553'),
    COUNT: (133, 'a7f2019d5bfde03443e7f30c168f531d3f3eb18c1d015b0427952cec52c20c3c'),
    BOUNDS: (148, '6296986a6ece4c874acccbbe48fb516275b5c65ba1c75010d16d7718c5b3b38b'),
}
CALLER = {GROUP: (ADD, 0x401ACD), COLLECT: (ADD, 0x401E2E), COUNT: (ADD, 0x401D1F), BOUNDS: (COUNT, 0x402134)}
CALLS = {GROUP: {}, COUNT: {'_Menu_TestTriangleInBounds': BOUNDS},
         COLLECT: {'_Menu_TestTriangleInBounds': BOUNDS}, BOUNDS: {'_Menu_TestPointInBounds': POINT}}
GROUPS, INDEX, CATALOG = 0x47C044, 0x47C048, 0x63C5C0
GROUP_DATA = {'_g_menuGroups': GROUPS, '_g_menuGroupCount': INDEX}
MALLOC, FREE = 0x469400, 0x4693B0
SLOTS, RECORD, ITEM, LIST, MODEL = 0x710000, 0x710040, 0x710100, 0x710300, 0x710400
MESH, RESULT, HEAP, END = 0x710800, 0x711000, 0x712000, 0x715000
ARGS = {GROUP: 1, COUNT: 7, COLLECT: 7, BOUNDS: 6, POINT: 8}
LAYER = 0x10000


def triangle(tag=17, layer=LAYER, coords=(0, 0, 4, 5, 0x4000, 0x4000)):
    return words(tag, 0, 0, 0, *coords, layer)


class MenuOracle(OriginalImage):
    def __init__(self, root, function):
        caller, site = CALLER[function]
        super().__init__(root, function, *BODIES[function], caller, site, *BODIES[caller])
        self.function = function
        assert self.image[GROUPS - BASE:INDEX - BASE + 4] == bytes(8)
        assert self.image[CATALOG - BASE:CATALOG - BASE + 4] == bytes(4)

    def observe(self, code, mode, caller):
        fn = self.function
        entry = CALLER[fn][0] if caller else fn if code is None else CANDIDATE
        vertex_count = {'vertices': 2, 'wrapped': 0x40000000}.get(mode, 0)
        total = {'empty': 0, 'negative': -1, 'one': 1}.get(mode, 5)
        mesh = END - 4 if mode == 'header-fault' else END - 8 if mode == 'record-fault' else MESH
        first = (mesh + 8 + vertex_count * 12) & 0xffffffff
        output = {'alias': first + 44, 'bad-output': END, 'short-output': END - 4}.get(mode, RESULT)
        bounds = LAYER, 0, 0, 0x4000, 0x4000
        if mode == 'inverted':
            bounds = LAYER, 5, 5, 4, 4
        if entry == ADD:
            args = ITEM, 33
        elif fn == GROUP:
            args = mesh,
        elif fn == BOUNDS and not caller:
            args = (END - 40 if mode == 'layer-fault' else first, *bounds)
        else:
            args = (output if fn == COLLECT else 0xfffffffc, mesh, *bounds)
        e = self.mapped(args, code, caller)
        e.mem_map(SLOTS, END - SLOTS)
        e.mem_write(HEAP, b'\xa5' * (END - HEAP))
        e.mem_write(RESULT, b'\x5a' * 64)
        e.mem_write(GROUPS, words(0 if entry == ADD else SLOTS, 0))
        e.mem_write(SLOTS, words(RECORD, RECORD + 24))
        e.mem_write(SLOTS + 16, words(RECORD + 48, RECORD + 72))
        e.mem_write(RECORD, b'\x55' * 96)
        e.mem_write(CATALOG, words(LIST))
        e.mem_write(LIST, words(MODEL, MODEL + 16, MODEL + 32, -1))
        e.mem_write(MODEL, words(0, mesh, 33, 0, 0, mesh, 33 if mode == 'twice' else 34, 0, 0, 0, 33))
        item = triangle(layer=LAYER + 1)
        e.mem_write(ITEM, words(0, 2 if mode == 'duplicate' else 1) + item + item)
        if mesh == MESH:
            e.mem_write(mesh, words(vertex_count, total))
            tag = (0xabcd1200 | mode) if isinstance(mode, int) else 17
            coords = [0, 0, 4, 5, 0x4000, 0x4000]
            if isinstance(mode, tuple):
                pos, value = mode
                coords[pos] = value
            e.mem_write(first, triangle(tag, 99 if mode == 'wrong-layer' else LAYER, coords)
                        + triangle(18, 0) + triangle(0xff) + triangle(20) + triangle())
        elif mode == 'record-fault':
            e.mem_write(mesh, words(0, 1))
        sizes, trace, points = [], [], []
        changed = False

        index_reads = 0

        def access(uc, kind, address, size, value, op):
            nonlocal changed, index_reads
            if op == 'read' and address == INDEX and mode == 'lookup-order':
                index_reads += 1
                if index_reads == 2:
                    uc.mem_write(GROUPS, words(SLOTS + 16))
                    changed = True
            if not (SLOTS <= address < END or GROUPS <= address < INDEX + 4 or address == CATALOG):
                return
            if mode == 'switch' and op == 'write':
                if address == RECORD:
                    uc.mem_write(GROUPS, words(SLOTS + 16))
                if address == RECORD + 52:
                    uc.mem_write(INDEX, words(1))
                    changed = True
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

        def helper(uc, address, size, data):
            nonlocal changed
            sp = uc.reg_read(UC_X86_REG_ESP) + 4
            if address == MALLOC:
                count = read_word(uc, sp)
                assert count <= 1024
                reply = HEAP + len(sizes) * 1024
                sizes.append(count)
                trace.append(('malloc', count, reply))
                uc.reg_write(UC_X86_REG_EAX, reply)
            elif address == FREE:
                trace.append(('free', read_word(uc, sp)))
            else:
                target = fn if address == CANDIDATE else address
                values = [read_word(uc, sp + i * 4) for i in range(ARGS[target])]
                trace.append(('call', target, *values))
                if target == POINT:
                    points.append(values)
                    if mode == 'change-layer' and len(points) == 1:
                        uc.mem_write(first + 40, words(0))
                        changed = True
                    if mode == 'stop-next' and len(points) == 1:
                        uc.mem_write(first + 44, words(20))
                        changed = True

        for address in (MALLOC, FREE):
            e.mem_write(address, b'\xc3')
        for address in (MALLOC, FREE, *ARGS, CANDIDATE):
            e.hook_add(UC_HOOK_CODE, helper, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        faults = execute(e, entry, args)
        result = None if faults or entry == ADD else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert bool(faults) == (mode in ('record-fault', 'header-fault', 'bad-output', 'short-output',
                                             'layer-fault'))
            assert changed == (mode in ('change-layer', 'switch', 'stop-next', 'lookup-order'))
            if entry == ADD:
                expected = [4, 24, 4, 8, 4, 24 if mode == 'twice' else 16]
                assert sizes == ([4, 24, 8, 16, 8, 16, 8] if mode == 'duplicate' else expected)
                assert read_word(e, INDEX) == 1
                assert e.mem_read(HEAP + 5 * 1024, 8) == words(first, first + 88)
            elif mode == 'normal':
                assert result == (4 if caller else {GROUP: 3, COLLECT: RESULT + 8, COUNT: 4, BOUNDS: 1}[fn])
                if fn == COLLECT:
                    assert e.mem_read(RESULT, 12) == words(first, first + 88, 0x5a5a5a5a)
            elif mode == 'lookup-order':
                assert read_word(e, RECORD + 4) == 1 and read_word(e, RECORD + 56) == 0
            elif mode == 'switch':
                assert read_word(e, RECORD + 52) == 1 and read_word(e, RECORD + 80) == 0
            elif mode == 'change-layer':
                assert points[1][0] == 0
            elif isinstance(mode, int):
                stopped = mode < 17 or mode == 20
                assert result == {GROUP: 0 if stopped else 3, COUNT: 0xfffffffc if stopped else 4,
                                  COLLECT: RESULT if stopped else RESULT + 8}[fn]
        return dict(final=dict(result=result, faults=faults, sizes=sizes, memory=digest(e.mem_read(SLOTS, END - SLOTS)),
                               globals=e.mem_read(GROUPS, 8).hex()), accesses=trace)

    def compare(self, variants):
        modes = ['normal', 'wrong-layer']
        if self.function == BOUNDS:
            modes += ['inverted', 'layer-fault', 'change-layer']
            modes += [(i, v) for i in range(6) for v in (-2147483648, -1, 0, 16384, 16385, 2147483647)]
            callers = ['normal', 'wrong-layer', 'change-layer', 'vertices']
        else:
            modes += ['empty', 'negative', 'one', 'vertices', 'wrapped', 'header-fault', 'record-fault']
            modes += list(range(256))
            if self.function == GROUP:
                modes += ['switch', 'lookup-order']
            else:
                modes += ['change-layer', 'stop-next', 'inverted']
            if self.function == COLLECT:
                modes += ['alias', 'bad-output', 'short-output']
            callers = ['normal', 'vertices', 'twice', 'duplicate']
        cases = []
        for caller, choices in ((False, modes), (True, callers)):
            for mode in choices:
                cases.append(row(f'caller-{caller}-{mode}', self.observe(None, mode, caller),
                                 {k: self.observe(v, mode, caller) for k, v in variants.items()}))
        return cases
