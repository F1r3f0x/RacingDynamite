"""Replay Lisa RGB lookup, palette searches and the two original filters."""
import hashlib
from itertools import product
import json
import struct

import pefile
from unicorn import (UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE,
                     UC_HOOK_MEM_INVALID, UC_PROT_NONE, UC_PROT_READ, UcError)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EFLAGS,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from memory_digest import memory_digest
from table_init.contract import (BASE, STACK, STOP, CANDIDATE, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)
from windows_tracking import load_target

F2, BLOCK, CACHE, NEAREST = 0x447fb0, 0x4481f0, 0x448620, 0x448860
SELECT, MIP, RACE = 0x447f40, 0x447280, 0x41b470
SPECS = {
    F2: (575, 'c2a1dafad6cd5449efcb166ed91a0fa82127000ccd8260a505ac07ae34228268'),
    BLOCK: (1069, 'e6d76b82caafa2d4908b3c93418f0fad5276780945e21e31f7d0a21f605cf9d3'),
    NEAREST: (165, '514967a861b2538d68928d3b5763c347ba7c218849c32e02c7e9e6836d3d70e1'),
    CACHE: (567, '9e9228c8aa20aec3aff552592d41b69fbebe6fbb127b10f13ad76f7e523818a1'),
    MIP: (830, 'f80d9fd72a38de85a68a58108a5cd8931f8604e359881314797d5aed1204307d'),
    SELECT: (97, '28688f6df24903d59a3c5ef8aadf50ea7256a4ee64a69b0ae727d46c2d4199f0'),
    RACE: (6396, '608ad600c99240eb198126fa91de7667e88add24f2f04e2ed263f81c2375b03f'),
}
LOOKUP, CUBE, PATHS, MODE = 0x4cdd18, 0x40000, 0x49c9c4, 0x47c040
RAM, SIZE = 0x700000, 0x20000
SOURCE, DEST, PALETTE, COLOR = 0x704800, 0x70c800, 0x714800, 0x718800
AUX = CANDIDATE + 0x2000
ULT, OPEN, READ, CLOSE, WRITE = 0x478920, 0x469390, 0x469170, 0x469100, 0x469b20
CALLS = {F2: {}, BLOCK: {}, NEAREST: {},
         CACHE: {'__ultoa': ULT, '_fopen': OPEN, '_fread': READ, '_fclose': CLOSE,
                 '_fwrite': WRITE, '_Lisa_FindNearestRGB24': AUX}}
TABLE = {'_g_lisaRgbPaletteLookup': LOOKUP}
DATA = {F2: TABLE, BLOCK: TABLE, NEAREST: {},
        CACHE: dict(TABLE, _g_lisaLookupPaths=PATHS, _g_fileReadMode=MODE)}


def cases(entry):
    if entry == CACHE:
        yield from cache_cases()
        return
    if entry == NEAREST:
        for color, style in product(((0, 0, 0), (255, 255, 255), (12, 14, 88),
                                     (-1, 90, 255), (128, 127, 129), (1, 1, 1),
                                     (46000, 0, 0), (46200, 0, 0), (46400, 0, -1),
                                     (2147483647, -2147483648, 65536), (-65537, 32768, 3),
                                     (100, 46200, 0), (0, 128, 46200), (0, 0, 46341)),
                                    ('zero', 'seed', 'ties', 'late', 'ramp')):
            yield dict(color=color, style=style)
        for history in (0, 1, 0xfedcba98, 0x80000000):
            yield dict(color=(46200, 0, 0), style='zero', history=history)
        for option in ('alias', 'unaligned', 'unaligned-color'):
            yield dict(color=(100, 50, 25), option=option)
        for fault in ('color', 'palette', 'red', 'green', 'blue', 'last'):
            yield dict(color=(0, 0, 0), fault=fault)
        yield dict(color=(46200, 0, 0), fault='green', style='zero')
        return
    for (width, height), stride, d in product(
            ((1, 1), (2, 1), (1, 3), (2, 2), (5, 3), (7, 4)),
            (0, 1, 8, -9, 256), (0,) if entry == F2 else (0, 1, 2, 8, -1)):
        yield dict(width=width, height=height, stride=stride, d=d, seed=width*13+height*3+d)
    for w, h in product((-2147483648, -1, 0, 1, 4), (-1, 0, 2)):
        yield dict(width=w, height=h, stride=-6, option='null')
    for option in ('in-place', 'forward', 'backward', 'palette', 'lookup', 'lookup-source',
                   'palette-source', 'white', 'black', 'edge', 'feedback', 'pad', 'cross'):
        for seed in (0, 63, 255):
            yield dict(width=6, height=4, stride=7, d=1, option=option, seed=seed)
    for fault in ('source', 'destination', 'palette', 'read-only', 'right', 'below',
                  'second', 'table', 'green', 'blue', 'past-row'):
        for stride in (-7, 7):
            yield dict(width=5, height=3, stride=stride, d=1, fault=fault)
    if entry == BLOCK:
        for distance, stride in product((2147483647, -2147483648, -2), (1, 2, -1, 0)):
            yield dict(width=4, height=2, stride=stride, d=distance)


def pattern(seed, size):
    # Unequal adjacent rows and channels, with a second period in the table.
    page = bytes((seed+19*i+(i >> 6)*43) & 255 for i in range(4096))
    return (page * ((size+4095)//4096))[:size]


def configure(e, entry, c):
    option, fault, seed = c.get('option'), c.get('fault'), c.get('seed', 37)
    p = PALETTE
    if entry == CACHE:
        return cache_args(e, c)
    if entry == NEAREST:
        color = COLOR
        if option == 'alias':
            color = p + 3
        if option == 'unaligned':
            p += 1
        if option == 'unaligned-color':
            color += 1
        style = c.get('style', 'seed')
        if style == 'zero':
            e.mem_write(p, bytes(768))
        if style == 'ramp':
            e.mem_write(p, bytes(i//3 for i in range(768)))
        if style == 'ties':
            e.mem_write(p, b'\x00\x01\x02\x02\x01\x00'*128)
        if style == 'late':
            e.mem_write(p, bytes([255])*765 + bytes(v & 255 for v in c['color']))
        e.mem_write(color, words(*c['color']))
        if fault == 'color':
            color = 0
        if fault == 'palette':
            p = 0
        if fault in ('red', 'green', 'blue', 'last'):
            p = RAM+SIZE-{'red': 0, 'green': 1, 'blue': 2, 'last': 765}[fault]
            if p < RAM+SIZE:
                e.mem_write(p, bytes(RAM+SIZE-p))
        return [color, p]
    src, dst = SOURCE, DEST
    stride = c['stride']
    if option == 'null':
        src = dst = p = 0
    if option == 'in-place':
        dst = src
    if option == 'forward':
        dst = src+1
    if option == 'backward':
        dst = src-1
    if option == 'palette':
        dst = p+4*seed
        e.mem_write(LOOKUP, bytes([seed])*CUBE)
    if option == 'lookup':
        dst = LOOKUP
        e.mem_write(p, bytes(1024))
    if option == 'lookup-source':
        src = LOOKUP+13
    if option == 'palette-source':
        src = p+1
    if option in ('white', 'black', 'feedback'):
        e.mem_write(p, bytes([255 if option == 'white' else 0])*1024)
        if option == 'feedback':
            e.mem_write(p+4*seed, bytes([255])*3)
            e.mem_write(LOOKUP, bytes([seed])*CUBE)
    if option == 'pad':
        e.mem_write(p, bytes([5, 80, 120, seed])*256)
    if option == 'edge':
        for y in range(c['height']):
            e.mem_write(src + y*stride, bytes([y*60])*c['width'])
        e.mem_write(p, b''.join(bytes((i, 0, 0, seed)) for i in range(256)))
        e.mem_write(LOOKUP, b''.join(bytes([i])*4096 for i in range(64)))
    if option == 'cross':
        dst = p - 3
        src = p - 8
    if fault == 'source':
        src = 0
    if fault == 'destination':
        dst = 0
    if fault == 'palette':
        p = 0
    if fault == 'read-only':
        e.mem_protect(dst & ~4095, 4096, UC_PROT_READ)
    if fault == 'right':
        src = RAM+SIZE-1
    if fault == 'below':
        src = RAM+SIZE-5 if stride > 0 else RAM
    if fault == 'second':
        dst = RAM+SIZE-1
    if fault == 'table':
        e.mem_protect(LOOKUP & ~4095, CUBE+4096, UC_PROT_NONE)
    if fault in ('green', 'blue'):
        e.mem_write(src-16, bytes(48))
        p = RAM+SIZE-(1 if fault == 'green' else 2)
    if fault == 'past-row':
        dst = RAM+SIZE-5 if stride > 0 else RAM
    args = [src, dst, c['width'], c['height'], stride, p, seed ^ 0xabcdefff]
    return args + ([c.get('d', 1)] if entry == BLOCK else [])


def cache_cases():
    for style, seed in product(('zero', 'ties', 'seed', 'ramp', 'once', 'late'), (0, 17, 43, 255)):
        yield dict(style=style, seed=seed, count=CUBE)
    for seed, option in product((19, 37), ('replace', 'alias', 'mode', 'path', 'close-fail')):
        yield dict(seed=seed, option=option, count=CUBE)
    for fault in ('palette', 'last', 'path', 'green', 'blue', 'table', 'after-open', 'alias-guard'):
        yield dict(fault=fault)
    for count, option in product((-1, 0, 1, 511, CUBE-1), ('head', 'alias', 'change')):
        yield dict(count=count, option=option, limit=5)
    # No per-access callback on complete misses: compare all returned and
    # written bytes plus every formatted path, mode, size and call in order.
    yield dict(count=-1, full=True, option='write-fail', style='late')
    yield dict(count=31, full=True, option='alias', style='seed')


def cache_args(e, c):
    p = PALETTE
    option, fault, style = c.get('option'), c.get('fault'), c.get('style')
    seed = c.get('seed', 37)
    if option == 'alias' or fault == 'alias-guard':
        p = LOOKUP
    if style == 'zero':
        e.mem_write(p, bytes(768))
    if style == 'once':
        e.mem_write(p, bytes(767)+bytes([seed]))
    if style == 'ties':
        e.mem_write(p, bytes([1, 1, 0, 1, 0, 1])*128)
    if style == 'ramp':
        e.mem_write(p, bytes(i//3 for i in range(768)))
    if style == 'late':
        e.mem_write(p, bytes([255])*765+bytes(3))
    if option == 'mode':
        e.mem_write(MODE, b'rt\0')
    if option == 'path':
        e.mem_write(PATHS+12, b'test\0')
    if fault in ('green', 'blue'):
        p = PALETTE + 0x800 - (1 if fault == 'green' else 2)
        e.mem_write(p, bytes(768))
    if fault == 'palette':
        p = 0
    if fault == 'last':
        p = RAM+SIZE-767
    if fault == 'path':
        e.mem_protect(PATHS & ~4095, 4096, UC_PROT_NONE)
    if fault == 'table' or fault == 'alias-guard':
        e.mem_protect(LOOKUP & ~4095, 4096, UC_PROT_READ)
    return [seed ^ 0xfedcba98, p]


def cache_hooks(e, c, args, trace, external):
    option, fault = c.get('option'), c.get('fault')
    count = c.get('count', -1)
    opens = 0
    lookup_writes = 0
    file = 0x7333a000

    def hook(uc, addr, size, data):
        nonlocal opens
        sp = uc.reg_read(UC_X86_REG_ESP)
        pc, a, b, d, f = struct.unpack('<5I', uc.mem_read(sp, 20))
        event = None
        if addr == ULT:
            assert a <= 0xffff and d == 16
            result = b
            uc.mem_write(b, f'{a:x}'.encode()+b'\0')
            event = ('ultoa', a, d)
        if addr == OPEN:
            opens += 1
            assert opens <= 2 and b == (MODE if opens == 1 else PATHS)
            path = bytes(uc.mem_read(a, 32)).split(b'\0')[0].decode()
            mode = bytes(uc.mem_read(b, 3)).split(b'\0')[0].decode()
            result = file if (count >= 0 if opens == 1 else option != 'write-fail') else 0
            event = ('open', path, b, mode, bool(result))
            if option == 'change':
                uc.mem_write(args[1], bytes(768))
            if fault in ('green', 'blue'):
                uc.mem_protect(PALETTE+0x800, 4096, UC_PROT_NONE)
            if fault == 'after-open':
                uc.mem_protect(args[1] & ~4095, 4096, UC_PROT_NONE)
        if addr in (READ, WRITE):
            assert a == LOOKUP and b == 1 and d == CUBE and f == file
            if addr == READ:
                assert opens == 1 and 0 <= count <= CUBE
                result = count
                payload = pattern(133, count)
                if count:
                    uc.mem_write(a, payload)
                if option == 'replace':
                    uc.mem_write(args[1], b'\x34'*768)
                event = ('read', a, b, d, result, digest(payload))
            else:
                assert opens == 2
                result = 7
                event = ('write', a, b, d, result, memory_digest(uc, a, d))
        if addr == CLOSE:
            assert a == file
            result = 0xffffffff if option == 'close-fail' or opens == 2 else 0
            event = ('close', result)
        assert event
        trace.append(event)
        external.append(event)
        uc.reg_write(UC_X86_REG_EAX, result)
        uc.reg_write(UC_X86_REG_ECX, 0xa1b2c3d4)
        uc.reg_write(UC_X86_REG_EDX, 0x13572468)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, pc)

    def limit(uc, kind, address, width, value, data):
        nonlocal lookup_writes
        lookup_writes += 1

    def protect_next(uc, address, width, data):
        nonlocal lookup_writes
        if lookup_writes == c['limit']:
            lookup_writes += 1
            uc.mem_protect(args[1] & ~4095, 4096, UC_PROT_NONE)

    if 'limit' in c:
        e.hook_add(UC_HOOK_CODE, protect_next)
        e.hook_add(UC_HOOK_MEM_WRITE, limit, begin=LOOKUP, end=LOOKUP+CUBE-1)
    for addr in (ULT, OPEN, READ, WRITE, CLOSE):
        e.hook_add(UC_HOOK_CODE, hook, begin=addr, end=addr)


class Review(OriginalImage):
    def __init__(self, root, entry):
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        self.image = pe.get_memory_mapped_image()
        self.entry = entry
        self.aux = None
        for addr, (length, sha) in SPECS.items():
            assert digest(pe.get_data(addr-BASE, length)) == sha
        for ptr, dest, args in ((0x447f6b, F2, 28), (0x447f98, BLOCK, 32),
                                (0x4474bc, F2, 28), (0x4474e4, BLOCK, 32),
                                (0x41b54f, CACHE, 8)):
            op, offset, cleanup = struct.unpack('<Bi3s', pe.get_data(ptr-BASE, 8))
            assert op == 0xe8 and ptr+5+offset == dest and cleanup == b'\x83\xc4'+bytes([args])
        assert pe.get_data(0x1b545, 10) == b'\xa1'+words(0x54f900)+b'\x83\xc0\x08\x50\x57'
        assert self.image[LOOKUP-BASE:LOOKUP-BASE+CUBE] == bytes(CUBE)
        assert self.image[PATHS-BASE:PATHS-BASE+32] == (
            b'wb\0\0.tab\0\0\0\0conv\0\0\0\0.\\levels\\\0\0\0')
        assert self.image[MODE-BASE:MODE-BASE+3] == b'rb\0'

    def observe(self, code, c, *, verbose=False):
        entry = self.entry
        seed = c.get('seed', 37)
        e = self.mapped((), code)
        e.mem_map(RAM, SIZE)
        e.mem_write(RAM, pattern(seed, SIZE))
        e.mem_write(LOOKUP, pattern(seed+3, CUBE))
        e.mem_write(STACK-0x800, pattern(seed+8, 0x800))
        e.mem_write(STACK-12, words(c.get('history', 0xcafebabe)))
        args = configure(e, entry, c)
        e.mem_write(STACK, words(STOP, *args))
        top = STACK + 4*(len(args)+1)
        e.reg_write(UC_X86_REG_FPCW, 0x27f if seed & 1 else 0x37f)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        trace, faults, external = [], [], []
        full = c.get('full', False)

        def access(uc, kind, addr, size, value, op):
            if not (BASE <= addr < BASE+self.size or RAM <= addr < RAM+SIZE
                    or op == 'w' and STACK <= addr < top):
                return
            if op == 'r':
                value = int.from_bytes(uc.mem_read(addr, size), 'little')
            trace.append((op, addr, size, value & ((1 << (size*8))-1)))

        def invalid(uc, kind, address, width, value, data):
            faults.append((kind, address, width))
            return False

        if entry == CACHE:
            if code is not None:
                assert self.aux
                e.mem_map(AUX, 4096)
                e.mem_write(AUX, self.aux)
            cache_hooks(e, c, args, trace, external)
        if not full:
            e.hook_add(UC_HOOK_MEM_READ, access, 'r')
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w')
        e.hook_add(UC_HOOK_MEM_INVALID, invalid)
        try:
            e.emu_start(entry if code is None else CANDIDATE, STOP,
                        count=0 if full else 500000, timeout=120000000 if full else 0)
        except UcError:
            if not faults:
                raise
        final = dict(faults=faults, memory=memory_digest(e, BASE, self.size),
                     arrays=memory_digest(e, RAM, SIZE), external=external,
                     stack=bytes(e.mem_read(STACK, top-STACK)).hex())
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            final['fp'] = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
            if entry == NEAREST:
                final['eax'] = e.reg_read(UC_X86_REG_EAX)
                if 'history' in c:
                    assert code is not None or final['eax'] == c['history']
        if entry == CACHE:
            final['cube'] = memory_digest(e, LOOKUP, CUBE)
        if verbose:
            return dict(final=final, accesses=trace)
        return dict(final=final, accesses=dict(count=len(trace), first=trace[:5], last=trace[-5:],
                    sha256=digest(json.dumps(trace, separators=(',', ':')).encode())))

    def compare(self, bodies):
        results = []
        for case in cases(self.entry):
            observed = self.observe(None, case)
            assert observed == self.observe(None, case)
            outputs = {name: self.observe(code, case) for name, code in bodies.items()}
            results.append(row(json.dumps(case, sort_keys=True), observed, outputs))
        assert len(results) == len({r['case'] for r in results})
        assert len(results) == {F2: 106, BLOCK: 238, NEAREST: 84, CACHE: 59}[self.entry]
        assert sum(bool(r['original']['final']['faults']) for r in results) == {
            F2: 24, BLOCK: 32, NEAREST: 7, CACHE: 23}[self.entry]
        return results
