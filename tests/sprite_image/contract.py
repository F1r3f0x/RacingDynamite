"""Check sprite image ownership and table updates with the original Windows helpers."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

IMAGE, HANDLE, CREATE_SITE, DELETE_SITE = 0x461360, 0x45C830, 0x45C8AD, 0x45C8DE
IMAGES, SCRATCH, CURSOR, LIST = 0x520380, 0x514B98, 0x51A998, 0x512C58
MALLOC, FREE, RELEASE = 0x469400, 0x4693B0, 0x4618B0
CALLS = {'_Gfx_GrowPointerTable': 0x45F560, '_Gfx_FreeBytes': 0x45F8B0,
         '_Gfx_AllocBytes': 0x45F4A0, '_Gfx_ReleaseSpritePackingStorage': RELEASE,
         '_Gfx_CopyAllocatedString': 0x460480, '_Gfx_AssignSpritePackingStorage': 0x461530}
PAGE, END, LARGE = 0x710000, 0x720000, 0x750000
SLOTS, ALT, SRC, OLD, OTHER = PAGE + 64, PAGE + 128, PAGE + 256, PAGE + 384, PAGE + 512
NAME, PIXELS, OBJECT, HEAP = PAGE + 640, PAGE + 672, PAGE + 704, PAGE + 4096
REGIONS = [(PAGE, END - PAGE), (LARGE, 0x20000), (IMAGES, 16), (SCRATCH, 64),
           (CURSOR, 4), (LIST, 4), (0x51FC00, 24), (0x51FE40, 4), (0x51FF58, 257 * 4)]


class ImageOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, IMAGE, 329, '81b591def47aa754c8a41dd4255ba978ad5ff82514ca2533537dd607077a2020',
                         HANDLE, CREATE_SITE, 207, '77a47f976fb496d9826b327cdf81fa38f527ee1a1fb3ce7085124b6ab39a0ec7')
        assert self.image[DELETE_SITE - BASE:DELETE_SITE - BASE + 5] == b'\xe8' + words(IMAGE - DELETE_SITE - 5)
        for base, length in REGIONS[2:]:
            assert self.image[base - BASE:base - BASE + length] == bytes(length)

    def observe(self, code, mode, image_id, delete, caller):
        source = 0 if delete else END - 12 if mode == 'short-input' else SRC
        args = (source, (OBJECT if image_id else 0) if caller else image_id)
        e = self.mapped(args, code, caller)
        if caller and code is not None:
            e.mem_write(DELETE_SITE + 1, words(CANDIDATE - DELETE_SITE - 5))
        for base, length in REGIONS[:2]:
            e.mem_map(base, length)
        e.mem_write(HEAP, b'\xa5' * (END - HEAP))
        cursor = {'grow': 5, 'grow-failure': 5, 'zero': 0, 'negative': -1,
                  'wrap': 0x7fffffff, 'scan': 1, 'scan-change': 1}.get(mode, 3 if delete else 1)
        capacity = 0x7fffffff if mode == 'wrap' else 5
        e.mem_write(IMAGES, words(cursor, 1984, capacity, SLOTS))
        e.mem_write(CURSOR, words(LIST if image_id else LIST + 4))
        e.mem_write(LIST, words(OBJECT))
        e.mem_write(OBJECT, words(image_id, 17, 18))
        e.mem_write(NAME, b'icon\0old\0')
        e.mem_write(PIXELS, b'abc-def-')
        e.mem_write(SRC, words(NAME, 3, 2 if mode == 'pack' else 0, 9, PIXELS, 4, *range(10, 20)))
        e.mem_write(OLD, words(NAME + 5, 3, 2, 7, PIXELS))
        e.mem_write(OTHER, words(0, 3, 0))
        e.mem_write(ALT + 4, words(OTHER))
        if mode in ('occupied', 'redirect-name', 'redirect-release', 'redirect-record', 'alias'):
            e.mem_write(SLOTS + 4, words(SRC if mode == 'alias' else OLD))
        if mode.startswith('scan'):
            e.mem_write(SLOTS + 8, words(OLD, OTHER))
        if mode == 'scan-full':
            e.mem_write(SLOTS + 16, words(OTHER))
        if mode == 'short-input':
            e.mem_write(source, words(NAME, 3, 0))
        if mode == 'wrap':
            # Change the second cursor read after a successful signed capacity check.
            e.mem_write(IMAGES, words(1))
        trace, sizes, freed, released = [], [], [], []
        reads = 0
        changed = False

        def access(uc, kind, address, size, value, op):
            nonlocal reads, changed
            if not any(a <= address < a + n for a, n in REGIONS):
                return
            if op == 'read':
                if address == IMAGES:
                    reads += 1
                    if reads == 2 and mode in ('live', 'wrap'):
                        uc.mem_write(IMAGES, words(2 if mode == 'live' else cursor))
                        changed = True
                if mode in ('scan-change', 'scan-base') and address == SLOTS + 8:
                    uc.mem_write(IMAGES + 8, words(3 if mode == 'scan-change' else 5, ALT))
                    changed = True
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

        def helper(uc, address, size, data):
            nonlocal changed
            sp = uc.reg_read(UC_X86_REG_ESP) + 4
            arg = read_word(uc, sp)
            if address == MALLOC:
                reply = LARGE if arg > 4096 else HEAP + len(sizes) * 4096
                if mode in ('failure', 'grow-failure') or (mode == 'name-failure' and sizes):
                    reply = 0
                elif mode == 'short-output' and not sizes:
                    reply = END - 12
                elif mode == 'overlap' and not sizes:
                    reply = SRC + 4
                elif mode == 'redirect-alloc' and not sizes:
                    uc.mem_write(IMAGES + 12, words(ALT))
                    changed = True
                sizes.append(arg)
                trace.append(('malloc', arg, reply))
                uc.reg_write(UC_X86_REG_EAX, reply)
            elif address == FREE:
                freed.append(arg)
                trace.append(('free', arg))
                if (mode == 'redirect-name' and len(freed) == 1 or
                        mode == 'redirect-record' and len(freed) == 2):
                    uc.mem_write(IMAGES + 12, words(ALT))
                    changed = True
            else:
                if address == RELEASE:
                    released.append(arg)
                    if mode == 'redirect-release':
                        uc.mem_write(IMAGES + 12, words(ALT))
                        changed = True
                count = 2 if address in (IMAGE, CANDIDATE, 0x460480) else 1
                trace.append(('call', IMAGE if address == CANDIDATE else address,
                              *(read_word(uc, sp + 4 * i) for i in range(count))))

        for address in (MALLOC, FREE):
            e.mem_write(address, b'\xc3')
        for address in (MALLOC, FREE, IMAGE, CANDIDATE, *CALLS.values()):
            e.hook_add(UC_HOOK_CODE, helper, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        entry = HANDLE if caller else IMAGE if code is None else CANDIDATE
        faults = execute(e, entry, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert bool(faults) == (mode in ('short-input', 'short-output', 'failure', 'grow-failure',
                                             'name-failure'))
            assert changed == (mode.startswith('redirect') or mode in ('scan-change', 'scan-base', 'live', 'wrap'))
            if mode == 'scan':
                assert read_word(e, IMAGES) == 4 and read_word(e, SLOTS + 4) == HEAP
            if mode in ('scan-base', 'scan-change', 'scan-full'):
                assert read_word(e, IMAGES) == {'scan-base': 4, 'scan-change': 3, 'scan-full': 5}[mode]
            if mode in ('negative', 'zero', 'wrap'):
                assert result == (cursor & 0xffffffff) and read_word(e, IMAGES) == ((cursor + 1) & 0xffffffff)
            if mode == 'live':
                assert result == 2 and read_word(e, IMAGES) == 3
            if mode == 'redirect-name':
                assert released == [OTHER]
            if mode == 'redirect-alloc':
                assert read_word(e, SLOTS + 4) == HEAP and read_word(e, OTHER) == HEAP + 4096
            if mode == 'grow':
                assert result == 5 and read_word(e, IMAGES + 8) == 1005 and freed == [SLOTS]
            if mode == 'pack':
                pixel = read_word(e, read_word(e, SLOTS + 4) + 16)
                assert pixel != PIXELS and e.mem_read(pixel, 3) == b'abc' and e.mem_read(pixel + 256, 3) == b'def'
            if delete and mode == 'occupied':
                assert freed == [NAME + 5, OLD] and read_word(e, IMAGES) == 1
            if caller:
                assert result == (0 if delete else OBJECT)
                assert read_word(e, OBJECT) == (0 if delete else 1)
        if len(trace) > 1000:
            trace = [('events', len(trace), digest(repr(trace).encode()))]
        return dict(final=dict(result=result, faults=faults, sizes=sizes, freed=freed, released=released,
                               memory=[digest(e.mem_read(a, n)) for a, n in REGIONS]), accesses=trace)

    def compare(self, variants):
        cases = []

        def compare_case(mode, image_id=0, delete=False, caller=False):
            args = mode, image_id, delete, caller
            case = row(f'{mode}-{image_id}-{delete}-{caller}', self.observe(None, *args),
                       {key: self.observe(code, *args) for key, code in variants.items()})
            if mode == 'redirect-name':
                assert not case['comparisons']['cached']['final_equal']
            if mode == 'scan':
                for key in ('negative', 'short'):
                    assert not case['comparisons'][key]['final_equal']
            cases.append(case)

        for delete in (True, False):
            for image_id in (-2147483648, -1, 0, 1, 4, 5, 2147483647):
                compare_case('empty', image_id, delete)
            for mode in ('occupied', 'redirect-name', 'redirect-release'):
                compare_case(mode, 1, delete)
            compare_case('occupied', 1, delete, True)
        for mode in ('grow', 'grow-failure', 'zero', 'negative', 'wrap', 'scan', 'scan-change',
                     'scan-base', 'scan-full',
                     'live', 'redirect-alloc', 'alias', 'short-input', 'short-output', 'failure',
                     'name-failure', 'overlap', 'pack', 'occupied'):
            compare_case(mode)
        compare_case('redirect-record', 1, True)
        compare_case('pack', caller=True)
        return cases
