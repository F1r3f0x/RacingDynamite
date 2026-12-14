"""Replay the Windows sprite page, strip and leaf lists, including allocator faults."""

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

IMAGE, ASSIGN, BUCKET, RELEASE = 0x461360, 0x461530, 0x4616C0, 0x4618B0
MALLOC, FREE, BLIT = 0x469400, 0x4693B0, 0x4612A0
TEMPLATE, HEAD, TABLE, IMAGES = 0x51FC00, 0x51FE40, 0x51FF58, 0x520380
ARENA, END, LARGE, PIXELS = 0x710000, 0x720000, 0x750000, 0x780000
PAGE, STRIP, LEAF, ENTRY = ARENA, ARENA + 128, ARENA + 256, ARENA + 384
DESC, SLOTS, HEAP, SOURCE = ARENA + 512, ARENA + 640, ARENA + 4096, ARENA + 768
REGIONS = [(ARENA, END - ARENA), (LARGE, 0x20000), (PIXELS - 4096, 0x11000),
           (TEMPLATE, 24), (HEAD, 4), (TABLE, 257 * 4), (IMAGES, 16)]
BODIES = {
    IMAGE: (329, '81b591def47aa754c8a41dd4255ba978ad5ff82514ca2533537dd607077a2020'),
    ASSIGN: (350, '028b7432fafcd6c13a8ea0d675bda862a30ca19e99fbd6a3ec3e9a4344f9c394'),
    BUCKET: (273, '6da9083d32b7bd4186fb626b6fb5fe0fc099a6d769e332c98805b6d9686700ed'),
    RELEASE: (419, '7563059eb087b1961ce5aac8901e5ed29574c2f1a9354e62ed943d5842fb0072'),
}
CALLER = {ASSIGN: (IMAGE, 0x461493), BUCKET: (ASSIGN, 0x4615F6), RELEASE: (IMAGE, 0x4613C0)}
COMMON = {'_Gfx_AllocBytes': 0x45F4A0, '_Gfx_FindSpritePackingGap': 0x461870,
          '_Gfx_LinkSpritePackingNode': 0x461690}
CALLS = {BUCKET: dict(COMMON, _Gfx_AddSpritePackingPage=0x4617E0),
         ASSIGN: dict(COMMON, _Gfx_AddSpritePackingBucket=BUCKET, _Gfx_CopySpriteDescriptorPixels=BLIT),
         RELEASE: {'_Gfx_FreeAlignedBytes': 0x461A60, '_Gfx_FreeBytes': 0x45F8B0}}
DATA = {'_g_spritePackingBuckets': TABLE, '_g_spritePackingPages': HEAD}
ARG_COUNTS = {0x4617E0: 0, 0x461870: 2, 0x461690: 3, BUCKET: 2, BLIT: 2,
              ASSIGN: 1, RELEASE: 1, 0x461A60: 1, 0x45F8B0: 1, 0x45F4A0: 1}


def node(e, address, start, end, pixels, children=0, previous=0, following=0):
    e.mem_write(address, words(start, end, pixels, children, previous, following))


def setup_insert(e, function, mode):
    if mode in ('new-page', 'fail-page', 'fail-pixels'):
        e.mem_write(HEAD, words(0))
        return
    if function == BUCKET:
        parent, first = PAGE, STRIP
        e.mem_write(TABLE + 8, words(ENTRY))
    else:
        parent, first = STRIP, LEAF
        if mode in ('new-strip', 'retry-height'):
            return
        e.mem_write(PAGE + 12, words(STRIP))
        node(e, STRIP, 0, 2, PIXELS)
        e.mem_write(TABLE + 8, words(ENTRY))
        e.mem_write(ENTRY, words(0, STRIP))
    if mode == 'gap-width':
        e.mem_write(parent + 12, words(first))
        node(e, first, 3, 7, PIXELS + 3)
    if mode in ('prefix', 'interior', 'exhausted', 'next', 'reread', 'scan-height'):
        e.mem_write(parent + 12, words(first))
        if mode == 'prefix':
            node(e, first, 9, 11, PIXELS + 9)
        elif mode in ('interior', 'reread'):
            node(e, first, 0, 4, PIXELS, following=first + 32)
            node(e, first + 32, 16, 22, PIXELS + 16, previous=first)
        else:
            node(e, first, 0, 256, PIXELS)
            if mode == 'next':
                if function == BUCKET:
                    e.mem_write(PAGE + 20, words(PAGE + 32))
                    node(e, PAGE + 32, 0, 0, PIXELS + 4096)
                else:
                    e.mem_write(ENTRY, words(ENTRY + 16))
                    e.mem_write(ENTRY + 16, words(0, STRIP + 32))
                    node(e, STRIP + 32, 2, 4, PIXELS + 512)


def setup_release(e, mode):
    e.mem_write(PIXELS - 4, words(PIXELS - 512))
    node(e, PAGE, 0, 0, PIXELS, STRIP)
    node(e, STRIP, 0, 2, PIXELS, LEAF)
    node(e, LEAF, 0, 3, PIXELS)
    e.mem_write(TABLE + 8, words(ENTRY))
    e.mem_write(ENTRY, words(0, STRIP))
    e.mem_write(DESC + 16, words(PIXELS))
    for label, parent, item in [('page', HEAD, PAGE), ('strip', PAGE + 12, STRIP),
                                ('leaf', STRIP + 12, LEAF), ('bucket', TABLE + 8, ENTRY)]:
        if mode == 'missing-' + label:
            e.mem_write(parent, words(0))
        if mode == 'wrong-' + label:
            e.mem_write(item + (4 if label == 'bucket' else 8), words(1))
        if not mode.startswith(label + '-'):
            continue
        if mode.endswith(('tail', 'middle')):
            e.mem_write(parent, words(item + 32))
            if label == 'bucket':
                e.mem_write(item + 32, words(item, 0))
            else:
                e.mem_write(item + 16, words(item + 32))
                e.mem_write(item + 32 + 20, words(item))
        if mode.endswith(('head', 'middle')):
            e.mem_write(item + (0 if label == 'bucket' else 20), words(item + 64))
            if label != 'bucket':
                e.mem_write(item + 64 + 16, words(item))


class PackingOracle(OriginalImage):
    def __init__(self, root, function):
        caller, site = CALLER[function]
        super().__init__(root, function, *BODIES[function], caller, site, *BODIES[caller])
        self.function = function
        for start, length in REGIONS[3:]:
            assert self.image[start - BASE:start - BASE + length] == bytes(length)

    def observe(self, code, mode, caller):
        fn = self.function
        width, height = 3, 2
        if isinstance(mode, tuple):
            width, height = mode
        args = (DESC,)
        if caller:
            if fn != BUCKET:
                args = (0, 1) if fn == RELEASE else (DESC, 1)
        elif fn == BUCKET:
            args = height, 0 if mode in ('new-page', 'fail-page', 'fail-pixels') else PAGE
        e = self.mapped(args, code, caller)
        for base, size in REGIONS[:3]:
            e.mem_map(base, size)
        e.mem_write(HEAD, words(PAGE))
        node(e, PAGE, 0, 0, PIXELS)
        e.mem_write(DESC, words(0, width, height, 0, SOURCE, 4, *range(6, 16)))
        e.mem_write(SOURCE, b'abc-def-')
        e.mem_write(IMAGES, words(2, 0, 3, SLOTS))
        if fn == RELEASE:
            setup_release(e, mode if isinstance(mode, str) else 'single')
            e.mem_write(SLOTS + 4, words(DESC))
            if isinstance(mode, tuple) and 1 <= height <= 256:
                e.mem_write(TABLE + 4 * height, words(ENTRY))
        else:
            setup_insert(e, ASSIGN if caller and fn == BUCKET else fn, mode)
        trace, sizes, freed = [], [], []
        changed = False
        height_reads = 0

        def access(uc, kind, address, size, value, op):
            nonlocal changed, height_reads
            if not any(a <= address < a + n for a, n in REGIONS):
                return
            if address == DESC + 8 and op == 'read':
                height_reads += 1
                if mode == 'second-height' and height_reads == 2:
                    uc.mem_write(address, words(257))
                    changed = True
            if op == 'write' and mode == 'reread' and address == HEAP and value == 4:
                uc.mem_write((STRIP if fn == BUCKET else LEAF) + 4, words(6))
                changed = True
            if op == 'read' and mode == 'gap-width' and address == STRIP + 12 and not changed:
                uc.mem_write(DESC + 4, words(4))
                changed = True
            if op == 'read' and mode == 'live-start' and address == PAGE + 8:
                uc.mem_write(HEAP, words(1))
                changed = True
            if op == 'read' and mode == 'scan-height' and address == HEAD:
                uc.mem_write(DESC + 8, words(3))
                changed = True
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

        def helper(uc, address, size, data):
            nonlocal changed
            sp = uc.reg_read(UC_X86_REG_ESP) + 4
            if address == MALLOC:
                size = read_word(uc, sp)
                reply = LARGE if size > 4096 else HEAP + len(sizes) * 256
                if mode in ('fail-first', 'fail-page') or (mode in ('fail-bucket', 'fail-pixels') and sizes):
                    reply = 0
                if mode == 'short':
                    reply = END - 12
                if mode == 'retry-height' and size == 8:
                    uc.mem_write(DESC + 8, words(0))
                    changed = True
                if mode == 'template':
                    uc.mem_write(TEMPLATE, words(1))
                    changed = True
                if mode == 'width':
                    uc.mem_write(DESC + 4, words(2))
                    changed = True
                sizes.append(size)
                trace.append(('malloc', size, reply))
                uc.reg_write(UC_X86_REG_EAX, reply)
            elif address == FREE:
                freed.append(read_word(uc, sp))
                trace.append(('free', freed[-1]))
                if mode == 'live-height' and freed[-1] == PAGE:
                    uc.mem_write(DESC + 8, words(3))
                    uc.mem_write(TABLE + 12, words(1234))
                    changed = True
            else:
                target = fn if address == CANDIDATE else address
                values = [read_word(uc, sp + i * 4) for i in range(ARG_COUNTS[target])]
                if target == BLIT:
                    # The 64-byte local snapshot can live at different stack addresses.
                    values[0] = uc.mem_read(values[0], 64).hex()
                trace.append(('call', target, *values))

        for address in (MALLOC, FREE):
            e.mem_write(address, b'\xc3')
        for address in (*ARG_COUNTS, MALLOC, FREE, CANDIDATE):
            e.hook_add(UC_HOOK_CODE, helper, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        entry = CALLER[fn][0] if caller else fn if code is None else CANDIDATE
        faults = execute(e, entry, args)
        result = None
        if not faults and (entry == IMAGE or (fn == BUCKET and not caller)):
            result = e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert bool(faults) == (mode in ('missing-strip', 'missing-leaf', 'missing-bucket', 'short',
                                             'fail-first', 'fail-page', 'fail-pixels', 'fail-bucket'))
            assert changed == (mode in ('reread', 'template', 'width', 'second-height', 'live-height',
                                       'retry-height', 'scan-height', 'gap-width', 'live-start'))
            if mode == 'gap-width':
                assert read_word(e, DESC + 16) == PIXELS and read_word(e, HEAP + 4) == 4
            if mode == 'live-start':
                assert read_word(e, HEAP + 8) == PIXELS + 256
            if mode == 'single':
                assert freed == [PIXELS - 512, PAGE, ENTRY, STRIP, LEAF] + ([DESC] if caller else [])
            if mode == 'live-height':
                assert read_word(e, TABLE + 8) == ENTRY and read_word(e, TABLE + 12) == 0
            if mode == 'reread':
                assert read_word(e, HEAP) == 4 and read_word(e, HEAP + 4) == 6 + (2 if fn == BUCKET else 3)
            if mode == 'new-page' and fn == ASSIGN:
                dst = read_word(e, (HEAP if caller else DESC) + 16)
                assert dst == LARGE + 65536
                assert e.mem_read(dst, 3) == b'abc' and e.mem_read(dst + 256, 3) == b'def'
            if mode == 'retry-height':
                assert read_word(e, TABLE + 8) and read_word(e, DESC + 16) == SOURCE
        if len(trace) > 1000:
            trace = [('events', len(trace), digest(repr(trace).encode()))]
        return dict(final=dict(faults=faults, result=result, sizes=sizes, freed=freed,
                               memory=[digest(e.mem_read(a, n)) for a, n in REGIONS]), accesses=trace)

    def compare(self, variants):
        fn = self.function
        if fn == RELEASE:
            modes = ['single', 'live-height']
            for level in ('page', 'strip', 'leaf', 'bucket'):
                modes += ['missing-' + level, 'wrong-' + level]
                modes += [level + '-' + position for position in ('head', 'middle', 'tail')]
            callers = ['single', 'strip-middle', 'leaf-head', 'wrong-page']
        else:
            modes = ['empty', 'new-page', 'next', 'prefix', 'interior', 'exhausted', 'reread', 'template',
                     'short', 'fail-first', 'fail-page', 'fail-pixels']
            if fn == ASSIGN:
                modes += ['new-strip', 'gap-width', 'width', 'second-height', 'retry-height', 'scan-height']
                callers = ['new-page', 'empty', 'interior', 'exhausted']
            else:
                modes += ['live-start', 'fail-bucket', (1, 0), (1, 256), (1, 257), (1, -1)]
                callers = ['new-page', 'new-strip']
        if fn != BUCKET:
            modes += [(0, 2), (-1, 2), (257, 2), (3, 0), (3, -1), (3, 257), (1, 1), (256, 1), (1, 256)]
        cases = []
        for caller, choices in ((False, modes), (True, callers)):
            for mode in choices:
                case = row(f'caller-{caller}-{mode}', self.observe(None, mode, caller),
                           {name: self.observe(code, mode, caller) for name, code in variants.items()})
                cases.append(case)
        return cases
