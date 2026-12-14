"""Compare model placement registration and item group cleanup with Windows."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words
from menu_triangles.contract import (ADD, BODIES, CATALOG, COLLECT, COUNT, FREE, GROUP, GROUP_DATA,
                                     GROUPS, INDEX, LAYER, MALLOC, triangle)

CLEAR, INIT = 0x401850, 0x420090
PLC, MSH = 0x54F9CC, 0x525E60
PAGE, END = 0x710000, 0x720000
SLOTS, OLD, ITEMS, COORDS, LAYERS = PAGE, PAGE + 128, PAGE + 256, PAGE + 384, PAGE + 512
PLACEMENTS, TABLE, ENTRY, MODEL, MESH = PAGE + 768, PAGE + 896, PAGE + 1024, PAGE + 2048, PAGE + 4096
HEAP, STEP = PAGE + 8192, 1024
CALLS = {CLEAR: {'_free': FREE},
         ADD: {'_malloc': MALLOC, '_free': FREE, '_Menu_CountGroupItems': GROUP,
               '_Menu_CountMatchingTriangles': COUNT, '_Menu_CollectMatchingTriangles': COLLECT}}
DATA = {CLEAR: GROUP_DATA, ADD: dict(GROUP_DATA, _g_lisaFreeObjectSlots=CATALOG)}
SCOPES = {CLEAR: (243, '7a9f4818dbe039cf216b416123b67b48cd445c6f9a87df90ea8a097d3c31188c', 0x420093),
          ADD: (*BODIES[ADD], 0x4200C5)}
ARG_COUNTS = {CLEAR: 0, ADD: 2, GROUP: 1, COUNT: 7, COLLECT: 7}


class GroupOracle(OriginalImage):
    def __init__(self, root, function):
        size, signature, site = SCOPES[function]
        super().__init__(root, function, size, signature, INIT, site, 78,
                         '0346b5b342372ab089b9c201b7a959500a4c41c8d2d64cf8bea2b4f799c4283e')
        self.function = function
        for start in (GROUPS, INDEX, CATALOG, PLC, MSH):
            assert self.image[start - BASE:start - BASE + 4] == bytes(4)

    def observe(self, code, mode, caller):
        fn = self.function
        args = () if caller or fn == CLEAR else (MESH, 0)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(HEAP, b'\xa5' * (END - HEAP))
        e.mem_write(PLC, words(PLACEMENTS))
        e.mem_write(MSH, words(MESH - 32))
        e.mem_write(PLACEMENTS, words(3 if mode == 'twice' else 2, 0, 249, 0, 0, 0,
                                      8, 250, 0, 0, 0, 8, 250, 0, 0, 0))
        if mode == 'no-placements':
            e.mem_write(PLACEMENTS, words(0))
        has_old = fn == CLEAR or mode in ('replace', 'two-old', 'switch-table')
        n = 2 if mode == 'two-old' else 1 if has_old else 0
        if mode == 'zero-count':
            n = 0
        if mode == 'negative-count':
            n = -1
        e.mem_write(GROUPS, words(SLOTS if has_old and mode != 'no-table' else 0, n))
        e.mem_write(SLOTS, words(0 if mode == 'null-group' else OLD, OLD + 32))
        e.mem_write(OLD, words(0 if mode == 'empty-group' else 3, 2, 1, COORDS, LAYERS, ITEMS))
        e.mem_write(OLD + 32, words(0, 1, 0, 0, 0, 0))
        e.mem_write(ITEMS, words(ITEMS + 64, 0, ITEMS + 96))
        if mode == 'null-items':
            e.mem_write(OLD + 20, words(0))
        if mode == 'no-fields':
            e.mem_write(OLD + 12, words(0, 0))
        e.mem_write(CATALOG, words(TABLE))
        e.mem_write(TABLE, words(ENTRY, ENTRY + 16, ENTRY + 32, -1))
        e.mem_write(ENTRY, words(0, MODEL, 0, 0, 0, MODEL, 0 if mode == 'twice' else 1, 0, 0, 0, 0))
        e.mem_write(MODEL, words(0, 3) + triangle() + triangle(18, 9) + triangle(21))
        if mode == 'no-catalog':
            e.mem_write(TABLE, words(-1))
        item = triangle(layer=LAYER + 1025, coords=(99, 1025, 0, 0, 0, 0))
        sequence = [item]
        if mode in ('duplicate', 'duplicate-change', 'triple'):
            sequence += [item]
        if mode == 'triple':
            sequence += [item]
        if mode == 'layer':
            sequence += [triangle(layer=2 * LAYER)]
        if mode in ('x', 'y', 'both'):
            sequence += [triangle(coords=(0 if mode == 'y' else -1, 0 if mode == 'x' else 0x4000, 0, 0, 0, 0))]
        if mode == 'empty':
            sequence = []
        if mode == 'terminator':
            sequence += [triangle(20), item]
        if mode == 'wrap':
            sequence = [triangle(coords=(0x7fffffff, -1, 0, 0, 0, 0))]
        e.mem_write(MESH, words(0, len(sequence)) + b''.join(sequence))
        sizes, freed, trace = [], [], []
        changed = False

        def access(uc, kind, address, size, value, op):
            nonlocal changed
            if not (PAGE <= address < END or address in (GROUPS, INDEX, CATALOG, MSH, PLC)):
                return
            if op == 'read':
                if mode == 'switch-item' and address == ITEMS and not changed:
                    uc.mem_write(OLD + 20, words(ITEMS + 4))
                    changed = True
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

        def helper(uc, address, size, data):
            nonlocal changed
            sp = uc.reg_read(UC_X86_REG_ESP) + 4
            if address == MALLOC:
                amount = read_word(uc, sp)
                index = len(sizes)
                assert amount <= STEP
                reply = 0 if mode == f'fail-{index}' else HEAP + index * STEP
                if mode == 'catalog-change' and index == 5:
                    uc.mem_write(TABLE, words(-1))
                    changed = True
                if mode == 'duplicate-change' and index == 6:
                    uc.mem_write(HEAP + 4 * STEP + 4, words(2 * LAYER))
                    changed = True
                if mode == 'stop-early' and index == 4:
                    uc.mem_write(MESH + 8, words(20))
                    changed = True
                sizes.append(amount)
                trace.append(('malloc', amount, reply))
                uc.reg_write(UC_X86_REG_EAX, reply)
            elif address == FREE:
                value = read_word(uc, sp)
                trace.append(('free', value))
                freed.append(value)
                if mode == 'switch-table' and len(freed) == 1:
                    uc.mem_write(GROUPS, words(SLOTS + 4))
                    changed = True
                if mode == 'shorten' and len(freed) == 1:
                    uc.mem_write(OLD, words(1))
                    changed = True
            else:
                target = fn if address == CANDIDATE else address
                trace.append(('call', target, *(read_word(uc, sp + i * 4) for i in range(ARG_COUNTS[target]))))

        for address in (MALLOC, FREE):
            e.mem_write(address, b'\xc3')
        for address in (MALLOC, FREE, CANDIDATE, *ARG_COUNTS):
            e.hook_add(UC_HOOK_CODE, helper, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        entry = INIT if caller else fn if code is None else CANDIDATE
        faults = execute(e, entry, args)
        if code is None:
            assert bool(faults) == (mode in ('null-group', 'null-items') or mode.startswith('fail-'))
            assert changed == (mode in ('shorten', 'switch-item', 'switch-table', 'catalog-change',
                                       'duplicate-change', 'stop-early'))
            if fn == CLEAR and mode == 'normal':
                assert freed == [ITEMS + 64, ITEMS + 96, COORDS, LAYERS, OLD, SLOTS]
            if mode == 'switch-item':
                assert freed == [0, ITEMS + 96, COORDS, LAYERS, OLD, SLOTS]
            if mode == 'shorten':
                assert freed == [ITEMS + 64, COORDS, LAYERS, OLD, SLOTS]
            if mode == 'switch-table':
                assert freed == [ITEMS + 64, OLD + 32, SLOTS + 4]
            if mode == 'zero-count':
                assert not freed and read_word(e, GROUPS) == SLOTS
            if fn == ADD and mode == 'normal':
                assert sizes == [4, 24, 4, 8, 4, 16]
                assert e.mem_read(HEAP + 5 * STEP, 12) == words(MODEL + 8, MODEL + 96, 0)
            if mode == 'duplicate-change':
                assert sizes[-1] == 8 and sum(v[:2] == ('call', COLLECT) for v in trace) == 2
            if mode == 'empty':
                assert sizes == [4, 24, 0, 0, 0] and read_word(e, INDEX) == 0
            if mode == 'duplicate':
                assert sizes[-2:] == [16, 8] and read_word(e, HEAP + 6 * STEP) == 0
            if mode == 'catalog-change':
                assert sizes[-1] == 16 and read_word(e, HEAP + 5 * STEP) == 0
        return dict(final=dict(faults=faults, sizes=sizes, freed=freed, globals=e.mem_read(GROUPS, 8).hex(),
                               memory=digest(e.mem_read(PAGE, END - PAGE))), accesses=trace)

    def compare(self, variants):
        if self.function == CLEAR:
            modes = ['normal', 'two-old', 'zero-count', 'negative-count', 'no-table', 'empty-group',
                     'null-group', 'null-items', 'no-fields', 'switch-table', 'switch-item', 'shorten']
            callers = ['normal', 'two-old', 'no-placements']
        else:
            modes = ['normal', 'replace', 'two-old', 'duplicate', 'triple', 'layer', 'x', 'y', 'both',
                     'empty', 'terminator', 'wrap', 'no-catalog', 'catalog-change', 'stop-early',
                     'duplicate-change', 'twice', *(f'fail-{i}' for i in range(6))]
            callers = ['normal', 'duplicate', 'twice', 'replace', 'no-placements']
        return [row(f'caller-{caller}-{mode}', self.observe(None, mode, caller),
                    {name: self.observe(code, mode, caller) for name, code in variants.items()})
                for caller, choices in ((False, modes), (True, callers)) for mode in choices]
