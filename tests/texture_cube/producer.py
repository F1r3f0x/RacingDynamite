"""Track texture bindings, complete tiling and all four 64-column strips."""
from itertools import product
from hashlib import sha256
import json
import struct

from unicorn import (UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE,
                     UC_HOOK_MEM_INVALID, UC_PROT_NONE, UC_PROT_READ, UcError)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EFLAGS,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG,
                              UC_X86_REG_FP7)
from font_scan.contract import FTOL, locked_conversion
from memory_digest import memory_digest
from oracle import (BASE, CANDIDATE, STACK, STOP, PRESERVED, VALUES, F2, BLOCK, MIP, LOOKUP, CUBE,
                    Review, pattern, words, row, digest, read_word)

SPAN, MENU = 0x4475c0, 0x40ca60
ALLOC, FREE = 0x4692c0, 0x4693b0
VECTOR, COUNT, TOUCH, NWORDS = 0x63c5d0, 0x63c5d4, 0x63b610, 0x63c5b0
MODE, ITER, RESET, NUMERIC = 0x49c9b4, 0x49c9bc, 0x49c9ac, 0x47adc0
RAM, END, HEAP, CAP = 0x700000, 0x730000, 0x1000000, 0x340000
SRC, RGB, LIST, HANDLE, OUT = 0x704000, 0x718000, 0x71b000, 0x71d000, 0x71e000
CHILDREN = {F2: 0x742000, BLOCK: 0x743000, SPAN: 0x744000}
NAMES = {F2: '_Lisa_FilterTexture2x2', BLOCK: '_Lisa_FilterTextureBlock',
         MIP: '_Lisa_GenerateMipmaps', SPAN: '_Lisa_GenerateTextureSpanTable'}
REGISTRY = {'_g_lisaOwnedAllocations': VECTOR, '_g_lisaOwnedAllocationCount': COUNT,
            '_g_lisaMemoryTouchRegions': TOUCH, '_g_lisaMemoryTouchWordCount': NWORDS}
DATA = {MIP: dict(REGISTRY, _g_lisaTextureExpansionMode=MODE, _g_lisaProjectionNumeric=NUMERIC,
                  _g_lisaMemoryTouchIteration=ITER, _g_lisaSceneResetState=RESET),
        SPAN: dict(REGISTRY, _g_lisaRgbPaletteLookup=LOOKUP)}
CALLS = {SPAN: {'_calloc': ALLOC, '_free': FREE},
         MIP: {'_calloc': ALLOC, '__ftol': FTOL, **{NAMES[k]: v for k, v in CHILDREN.items()}}}


def cases(entry):
    if entry == SPAN:
        for h, style in ((0, 'seed'), (-1, 'zero'), (-64, 'zero'), (1, 'seed'), (1, 'zero'),
                         (2, 'collision'), (2, 'legacy'), (2, 'ramp'), (2, 'repeated'), (3, 'seed'),
                         (3, 'strips'), (4, 'zero')):
            yield dict(height=h, style=style)
        for nth in range(1, 6):
            yield dict(fail=nth, style='repeated')
        for option in ('source', 'right', 'below', 'palette', 'green', 'destination', 'list',
                       'readonly', 'table', 'first-store', 'last-pointer', 'odd', 'aligned',
                       'end-align', 'alias-output', 'alias-touch', 'alias-palette',
                       'alias-table', 'alias-source', 'redirect', 'skip-lookup', 'guard-cache'):
            yield dict(option=option)
        return
    for levels, mode in product((-1, 0, 1, 2, 3, 5, 6, 7), (0x13131313, -1)):
        yield dict(levels=levels, mode=mode)
    for width, tile, height in ((64, 64, 100), (64, 64, 0), (0, 8, 7), (7, 2, 3),
                                (63, 1, 2), (128, 1, 3), (256, 3, 2), (257, 1, 1),
                                (0, 1, 1), (-1, 1, 2), (1, 0, 4), (256, -1, -1),
                                (2, -1, 3), (128, 1, -2), (256, -1, -2147483648)):
        yield dict(levels=3, width=width, tile=tile, height=height)
    for levels, geometry in product((1, 2, 3), ('zero', 'expanded')):
        yield dict(levels=levels, mode=0, height=0 if geometry == 'zero' else 2)
    for precision, rounding, weight in product((0x7f, 0x27f, 0x37f), (0, 0x400, 0x800, 0xc00),
                                               (0, -1, 800, 256001, 0x7fffffff, 0xabcdef01)):
        yield dict(levels=3, height=1, tile=2, cw=precision|rounding, weight=weight, live=True)
    yield dict(levels=-2147483648, height=1, tile=0)
    for option in ('source', 'palette', 'green', 'blue', 'last', 'list', 'readonly',
                   'handle', 'table', 'odd', 'aligned', 'end-align', 'alias-mode',
                   'alias-owned', 'alias-touch', 'alias-count', 'redirect', 'reset-mode',
                   'change-source', 'late-table', 'readonly-late', 'negative-count'):
        yield dict(levels=3, option=option)
    for nth in range(1, 5):
        yield dict(levels=3, mode=0, fail=nth)
    for nth in range(1, 4):
        yield dict(levels=3, fail=nth, height=0)


def prepare(e, parent, c):
    option, style = c.get('option'), c.get('style')
    height = c.get('height', 2)
    src, rgb, vector, table, handle = SRC, RGB, LIST, OUT, HANDLE
    if style == 'zero' or option == 'skip-lookup':
        e.mem_write(src, bytes(2048))
    if style in ('collision', 'legacy'):
        # Only (34,254,64,1) evicts the zero key. Its historical comparator
        # (32,255,64,1) maps to slot 255, with no effect on a later zero.
        e.mem_write(src, bytes(2048))
        e.mem_write(src+2, bytes([34, 254] if style == 'collision' else [32, 255]))
        e.mem_write(LOOKUP, bytes([90])*CUBE)
        e.mem_write(src+258, bytes([64, 1]))
    if style == 'repeated':
        e.mem_write(src, bytes([91])*2048)
    if style == 'strips':
        e.mem_write(src, b''.join(bytes([i])*64 for i in range(1, 5))*4)
    if style == 'ramp':
        e.mem_write(src, bytes(range(256))*8)
    if option in ('green', 'blue', 'last'):
        rgb = END-{'green': 1, 'blue': 2, 'last': 767}[option]
        if not parent:
            e.mem_write(src, b'\0\0')
    if option == 'source':
        src = 0
    if option == 'palette':
        rgb = 0
    if option == 'right':
        src = END-1
    if option == 'below':
        src = END-256
    if option == 'list':
        vector = 0
    if option == 'destination':
        table = 0
    if option == 'last-pointer':
        table = END-60
    if option == 'alias-output':
        table = LIST+8
    if option == 'alias-touch':
        table = TOUCH+4
        handle = TOUCH+12
    if option == 'alias-source':
        table = src
    if option == 'alias-palette':
        table = rgb
    if option == 'alias-table':
        table = LOOKUP
    if option in ('skip-lookup', 'table'):
        e.mem_protect(LOOKUP & ~4095, CUBE+4096, UC_PROT_NONE)
    e.mem_write(VECTOR, words(vector, -1 if option == 'negative-count' else 2))
    e.mem_write(NWORDS, words(3 if option == 'odd' else 4))
    e.mem_write(TOUCH, pattern(15, 128))
    e.mem_write(MODE, words(c.get('mode', 0x13131313)))
    e.mem_write(ITER, words(33))
    e.mem_write(RESET, words(97))
    if parent:
        handle = {'alias-mode': MODE, 'alias-owned': LIST+8,
                  'alias-count': COUNT}.get(option, handle)
        if option == 'alias-count':
            src = 2
        e.mem_write(handle, words(src))
        if option == 'handle':
            handle = 0
        if option == 'readonly':
            e.mem_protect(handle & ~4095, 4096, UC_PROT_READ)
        return (handle, c.get('weight', 500), 0xa5a5a5a5, c['levels'], c.get('width', 64),
                c.get('tile', 2), height, 0x76543210, rgb)
    if option == 'readonly':
        e.mem_protect(table & ~4095, 4096, UC_PROT_READ)
    return (src, rgb, 0x76543210, height, table)


class Producer(Review):
    def __init__(self, root, entry):
        super().__init__(root, entry)
        self.runtime = locked_conversion(root, self.image)
        self.children = {}
        for addr, n, sha in (
                (MENU, 760, 'd69fbcc27ff1192a47e216a88ba70901d0652e0bd1addf885f191ad300135caf'),
                (SPAN, 2377, '9af6f28ef9dcc4087f602e91912deff28c474c289f38037bae405f6479b97f52')):
            assert digest(self.image[addr-BASE:addr-BASE+n]) == sha
        for site, dest, size in ((0x40cc5a, MIP, 36), (0x41b525, MIP, 36),
                                 (0x41b58c, MIP, 36), (0x41b5b8, MIP, 36),
                                 (0x4475a9, SPAN, 20)):
            op, disp, cleanup = struct.unpack_from('<Bi3s', self.image, site-BASE)
            assert op == 0xe8 and site+5+disp == dest and cleanup == b'\x83\xc4'+bytes([size])
        assert self.image[MODE-BASE:MODE-BASE+4] == words(0x13131313)
        assert self.image[NUMERIC-BASE+80:NUMERIC-BASE+92] == struct.pack('<df', 1/128, 2.0)

    def observe(self, code, c, *, verbose=False):
        parent = self.entry == MIP
        e = self.mapped((), code)
        if code is not None and parent:
            assert set(self.children) == set(CHILDREN)
            for key, dest in CHILDREN.items():
                e.mem_map(dest, 4096)
                e.mem_write(dest, self.children[key])
        e.mem_map(RAM, END-RAM)
        e.mem_map(HEAP, CAP)
        e.mem_write(HEAP, b'\xcc'*CAP)
        e.mem_write(RAM, pattern(53, END-RAM))
        e.mem_write(STACK-2048, b'\x6a'*2048)
        e.mem_write(LOOKUP, pattern(43, CUBE))
        args = prepare(e, parent, c)
        e.mem_write(STACK, words(STOP, *args))
        e.reg_write(UC_X86_REG_FPCW, c.get('cw', 0x37f))
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        if c.get('live'):
            e.reg_write(UC_X86_REG_FP7, (0xc000000000000000, 0x3fff))
            e.reg_write(UC_X86_REG_FPTAG, 0x3fff)
            e.reg_write(UC_X86_REG_FPSW, 7 << 11)
        option = c.get('option')
        collision = c.get('style') in ('legacy', 'collision')
        replacements = []
        cursor = HEAP
        calls, faults, events, stores = [], [], [], sha256()
        cache, clears, accesses, allocations, freed = 0, 0, 0, 0, False

        def observe(event):
            nonlocal accesses
            accesses += 1
            if verbose or len(events) < 6:
                events.append(event)
            stores.update(repr(event).encode('ascii') + b'\n')

        def call(event):
            calls.append(event)
            observe(event)

        def access(uc, kind, addr, size, value, op):
            nonlocal clears
            if cache and clears < 65537 and cache <= addr < cache + 20*65536:
                # Summarize only the consecutive cache-key clear. Every
                # individual address, width, value and operation is checked.
                assert op == 'w' and size == 4
                if clears == 0:
                    assert addr == cache and value == 1
                    observe(('start-clear', addr, 1))
                else:
                    assert addr == cache+20*(clears-1) and value == 0
                clears += 1
                if clears == 65537:
                    observe(('end-clear', addr, clears))
                return
            if (collision and cache <= addr < cache+20*65536 and op == 'w' and
                    size == 4 and (addr-cache) % 20 == 0):
                replacements.append(((addr-cache)//20, value & 0xffffffff))
            if op == 'r':
                value = int.from_bytes(uc.mem_read(addr, size), 'little')
            observe((op, addr, size, value & ((1 << (8*size))-1)))

        def allocation(uc, addr, size, data):
            nonlocal cursor, cache, allocations, freed
            sp = uc.reg_read(UC_X86_REG_ESP)
            pc, x, y = struct.unpack('<3I', uc.mem_read(sp, 12))
            if addr == ALLOC:
                allocations += 1
                n = x*y
                result = 0
                if allocations != c.get('fail') and n <= 0x140000:
                    bias = {'aligned': 0, 'end-align': 1}.get(option, 0x1370)
                    result = cursor+bias
                    cursor = (result+n+0x10fff) & ~65535
                    assert cursor <= HEAP+CAP
                    uc.mem_write(result, bytes(n))
                if y == 20:
                    assert x == 65536
                    cache = result
                    if option == 'guard-cache':
                        uc.mem_protect((result+20480) & ~4095, 4096, UC_PROT_READ)
                if allocations == 2:
                    if option == 'redirect':
                        uc.mem_write(VECTOR, words(LIST+128))
                        uc.mem_write(NWORDS, words(9))
                    if option == 'first-store':
                        uc.mem_protect((result+65535) & ~65535, 4096, UC_PROT_READ)
                    if option == 'change-source':
                        uc.mem_write(HANDLE, words(0))
                    if option == 'reset-mode':
                        uc.mem_write(MODE, words(0))
                    if option == 'late-table':
                        uc.mem_write(LOOKUP, bytes([8])*CUBE)
                    if option == 'readonly-late':
                        uc.mem_protect(HANDLE, 4096, UC_PROT_READ)
                call(('calloc', x, y, result))
            else:
                assert addr == FREE and x == cache and clears == 65537 and not freed
                freed = True
                call(('free', x, memory_digest(uc, x, 20*65536)))
                result = 0x55555555
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0xddeeff00)
            uc.reg_write(UC_X86_REG_EDX, 0xa1a2a3a4)
            uc.reg_write(UC_X86_REG_EIP, pc)
            uc.reg_write(UC_X86_REG_ESP, sp+4)

        def child(uc, addr, size, key):
            n = {F2: 7, BLOCK: 8, SPAN: 5}[key]
            sp = uc.reg_read(UC_X86_REG_ESP)
            vals = struct.unpack('<'+'I'*n, uc.mem_read(sp+4, 4*n))
            assert vals[1 if key == SPAN else 5] == STACK-1024
            call(('child', key, vals))

        def convert(uc, addr, size, data):
            call(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX),
                  uc.reg_read(UC_X86_REG_FPCW)))

        def invalid(uc, kind, address, width, value, data):
            faults.append((kind, address, width))
            return False

        def trap(uc, number, data):
            assert number == 0
            faults.append(('divide', number))
            uc.emu_stop()

        for a in (ALLOC, FREE):
            e.hook_add(UC_HOOK_CODE, allocation, begin=a, end=a)
        e.hook_add(UC_HOOK_CODE, convert, begin=FTOL+38, end=FTOL+38)
        if parent:
            for key, addr in CHILDREN.items():
                addr = key if code is None else addr
                e.hook_add(UC_HOOK_CODE, child, key, begin=addr, end=addr)
        regions = [(BASE, BASE+self.size-1), (RAM, END-1), (HEAP, HEAP+CAP-1)]
        if parent:
            regions.append((STACK-1024, STACK-1))
        for start, stop in regions:
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=start, end=stop)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=start, end=stop)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=STACK, end=STACK+4*len(args)+3)
        e.hook_add(UC_HOOK_MEM_INVALID, invalid)
        e.hook_add(UC_HOOK_INTR, trap)
        try:
            e.emu_start(self.entry if code is None else CANDIDATE, STOP, count=60000000)
        except UcError:
            if not faults:
                raise
        final = dict(faults=faults, memory=memory_digest(e, BASE, self.size),
                     arrays=memory_digest(e, RAM, END-RAM), heap=memory_digest(e, HEAP, CAP),
                     calls=calls, clears=clears, cw=e.reg_read(UC_X86_REG_FPCW),
                     args=bytes(e.mem_read(STACK, 4*(len(args)+1))).hex())
        if parent:
            final['palette'] = memory_digest(e, STACK-1024, 1024)
        if collision:
            assert not faults
            first = read_word(e, OUT)
            pair = [read_word(e, first+x*4) for x in (0, 4)]
            final.update(replacements=replacements, sample=pair)
            if code is None and c['style'] == 'collision':
                assert (0, 0x0140fe22) in replacements and (0, 0) in replacements
                assert pair == [0, 0x5a5a5a5a]
            elif code is None:
                assert (255, 0x0140ff20) in replacements and (0, 0) not in replacements
                assert pair == [0, 0]
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert bool(cache) == freed
            if parent:
                final['eax'] = e.reg_read(UC_X86_REG_EAX)
            final['fp'] = [e.reg_read(r) for r in (UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
            if c.get('live'):
                final['prior'] = e.reg_read(UC_X86_REG_FP7)
        if verbose:
            return dict(final=final, accesses=events)
        return dict(final=final, accesses=dict(count=accesses, first=events, sha256=stores.hexdigest()))

    def compare(self, bodies):
        results = []
        for case in cases(self.entry):
            observed = self.observe(None, case)
            assert observed == self.observe(None, case)
            outputs = {name: self.observe(code, case) for name, code in bodies.items()}
            results.append(row(json.dumps(case, sort_keys=True), observed, outputs))
        assert len(results) == len({r['case'] for r in results})
        assert len(results) == {MIP: 139, SPAN: 39}[self.entry]
        assert sum(bool(r['original']['final']['faults']) for r in results) == {
            MIP: 20, SPAN: 17}[self.entry]
        return results
