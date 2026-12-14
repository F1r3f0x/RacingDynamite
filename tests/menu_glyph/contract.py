"""Replay menu tile reads and transparent stores, including the real node caller."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, row, words

GLYPH, NODE = 0x401730, 0x4011c0
GLYPH_SHA = 'e75ff3c85aa1add3a8643d5d3aff3714808eaf1e38a96d81b51843289793ab75'
NODE_SHA = '583dd156579e473a7de80266242ff37f92fca9d789c37d54fb8f3e4a408e011a'
SITES = (0x401322, 0x40137a, 0x4013d4, 0x401488, 0x4014e4, 0x401541,
         0x4015e2, 0x401629, 0x401674, 0x4016bd)
PAGE, END, SRC, DST = 0x710000, 0x722000, 0x711000, 0x71c000
PITCH, SURFACE, MAP, LOWER = 0x4bcc40, 0x4bcc44, 0x4bcc48, 0x4bcd48
BUFFER, UPPER, SPAN, HEAD = 0x4bcd50, 0x4bcd54, 0x4bcd58, 0x47c030
COLORS = bytes((i + 37) % 256 for i in range(256))
ARENA = bytes((i + 11) % 256 if i % 7 else 0 for i in range(END - PAGE))


class GlyphOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, GLYPH, 268, GLYPH_SHA, NODE, SITES[0], 1293, NODE_SHA)
        for site in SITES:
            assert self.image[site - BASE:site - BASE + 5] == b'\xe8' + words(GLYPH - site - 5)
        assert self.image[PITCH - BASE:SPAN - BASE + 4] == bytes(SPAN + 4 - PITCH)
        self.bindings = dict(_g_menuCharRemapTable=MAP, _g_menuGlyphRemapLower=LOWER,
                             _g_menuGlyphRemapUpper=UPPER)

    def observe(self, code, mode, upper=1, lower=0, width=16, height=19, pitch=31):
        caller = mode.startswith('node')
        src, dst = SRC, DST
        if mode == 'alias':
            dst = src + (height - 1) * width + 1
        elif mode == 'palette':
            dst = MAP
        elif mode == 'read-fault':
            src = PAGE - 2 * width
        elif mode == 'write-fault':
            dst = END - 5
        elif mode == 'null':
            src = dst = 0
        args = (PAGE,) if caller else (src, width, height, dst, pitch)
        e = self.mapped(args, code, caller)
        if code is not None and caller:
            for site in SITES[1:]:
                e.mem_write(site + 1, words(CANDIDATE - site - 5))
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(PAGE, ARENA)
        e.mem_write(DST - 1024, b'\xa5' * 12288)
        e.mem_write(MAP, COLORS)
        e.mem_write(UPPER, words(upper))
        e.mem_write(LOWER, words(lower))
        if caller:
            e.mem_write(PITCH, words(96, DST))
            e.mem_write(BUFFER, words(SRC))
            e.mem_write(HEAD, words(PAGE))
            e.mem_write(PAGE, words(8, 40, 1, 3, lower, 0))
            if mode != 'node':
                shift = {'node-above': 5, 'node-below': -7, 'node-gap': 18}[mode]
                y = 2 if mode == 'node-below' else 0
                e.mem_write(PAGE + 20, words(PAGE + 32))
                e.mem_write(PAGE + 32, words(8 + shift, 40 + shift, y, 3, upper, 0))
        if mode == 'colors':
            e.mem_write(SRC, bytes(range(256)) * 19)
        if mode == 'palette':
            e.mem_write(SRC, bytes(range(16)) * 19)
        trace, calls = [], []
        changed = False

        def access(uc, kind, address, size, value, op):
            nonlocal changed
            if not (PAGE <= address < END or PITCH <= address <= SPAN or address == HEAD):
                return
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & ((1 << (size * 8)) - 1)))
            if mode == 'change' and not changed and op == 'write':
                uc.mem_write(LOWER, words(1))
                uc.mem_write(UPPER, words(0))
                changed = True

        def entering(uc, address, size, data):
            calls.append(struct.unpack('<5I', uc.mem_read(uc.reg_read(UC_X86_REG_ESP) + 4, 20)))

        entry = GLYPH if code is None else CANDIDATE
        if caller:
            e.hook_add(UC_HOOK_CODE, entering, begin=entry, end=entry)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        faults = execute(e, NODE if caller else entry, args)
        if code is None:
            if mode in ('read-fault', 'write-fault'):
                assert len(faults) == 1 and any(t[0] == 'write' for t in trace)
                # The source byte at the first out-of-range destination is transparent.
                assert faults[0][1] == (END + 1 if mode == 'write-fault' else PAGE - width)
            else:
                assert not faults
                if caller:
                    assert calls and all(c[2] == 19 and c[4] == 96 for c in calls)
                    if mode == 'node':
                        assert len(calls) == 4 and calls[0] == (SRC, 16, 19, DST + 22 * 96 + 5, 96)
                else:
                    assert [t[1] for t in trace if t[1] in (UPPER, LOWER)] == [UPPER, LOWER]
                    if mode in ('normal', 'colors', 'change'):
                        assert changed == (mode == 'change')
                        for y in range(19):
                            data = e.mem_read(src + (height - 1 - y) * width, width)
                            remap = upper if y < 10 else 1 if changed else lower
                            expected = bytes((COLORS[v] if remap == 1 else v) if v else 0xa5 for v in data)
                            assert e.mem_read(dst + pitch * y, width) == expected
        return dict(final=dict(faults=faults, calls=calls, arena=digest(e.mem_read(PAGE, END - PAGE)),
                               globals=e.mem_read(PITCH, SPAN + 4 - PITCH).hex()),
                    accesses=dict(count=len(trace), sha256=digest(repr(trace).encode())))

    def compare(self, variants):
        cases = [('normal', u, l) for u in (0, 1, 2, -1) for l in (0, 1, 2, -1)]
        cases += [('normal', 0, 1, 5, height, -13) for height in (-1, 0, 1, 18, 20, 30)]
        cases += [('null', 1, 1, w) for w in (-2, 0)]
        cases += [('palette', 1, 1, 16, 19, 0), ('colors', 1, 1, 256, 19, 256)]
        cases += [(mode,) for mode in ('change', 'alias', 'read-fault', 'write-fault')]
        cases += [(mode, u, 1 - u) for mode in ('node', 'node-above', 'node-below', 'node-gap') for u in (0, 1)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
