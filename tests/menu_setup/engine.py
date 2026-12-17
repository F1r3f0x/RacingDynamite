"""Exercise the complete engine initializer with allocation faults and masked x87."""
from itertools import product
import json
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UcError
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG,
                              UC_X86_REG_FP7, UC_X86_REG_ESP, UC_X86_REG_EIP,
                              UC_X86_REG_EFLAGS)
from table_init.contract import (BASE, STACK, CANDIDATE, STOP, PRESERVED, VALUES,
                                 OriginalImage, digest, row, words, read_word)
from memory_digest import memory_digest

ENGINE, MENU, RACE = 0x4468d0, 0x4029a0, 0x41b470
ALLOC, NUMERIC = 0x4692c0, 0x47adc0
OWNERS, COUNT, TOUCH, NWORDS = 0x63c5d0, 0x63c5d4, 0x63b610, 0x63c5b0
SINE, COSINE, BUCKETS = 0x63b5f4, 0x63b5f8, 0x63b5e8
HEAP, LIMIT = 0x1000000, 0x1200000
REG = (OWNERS, 0x63c5cc, 0x63c5fc, BUCKETS, 0x63c5f0, 0x63c5ec,
       0x63b600, 0x63c5c8, 0x63c600, SINE)
SIZES = ((5000, 4), (1500, 4), (3000, 4), (6200, 4), (1, 168),
         (20000, 12), (14000, 8), (1000, 4), (150000, 4), (8100, 4))
CALLS = {'_calloc': ALLOC}
DATA = dict(zip(('_g_lisaOwnedAllocations', '_g_lisaVisibleObjects',
                 '_g_lisaVisibleSubmeshes', '_g_lisaDepthBuckets', '_g_lisaCamera',
                 '_g_lisaVertexStorage', '_g_lisaDepthCommands', '_g_lisaTextureSheets',
                 '_g_lisaRasterPacketStorage', '_g_lisaSineBacking'), REG, strict=True),
            _g_lisaOwnedAllocationCount=COUNT, _g_lisaCosineBacking=COSINE,
            _g_lisaMemoryTouchRegions=TOUCH, _g_lisaMemoryTouchWordCount=NWORDS,
            _g_lisaDrawCommands=0x63c5bc, _g_lisaProjectionNumeric=NUMERIC)


def cases():
    for precision, rounding, live in product((0x7f, 0x27f, 0x37f), range(0, 0x1000, 0x400), (0, 1)):
        yield dict(cw=precision | rounding, live=live, start=3 if live else 0)
    for index, start in product(range(10), (0, 5)):
        yield dict(fail=index, start=start)
    for i in (1, 2, 27, 993, 994, 995, 996, 997, 998, 999):
        yield dict(start=i, poison=True)
    for i in range(6):
        yield dict(start=((LIMIT - TOUCH)//4-i) & 0xffffffff)
    for index in (0, 3, 4, 9):
        for length in (0, 4, 8, 32):
            yield dict(cut=index, prefix=length)
    for index in (1, 2, 3, 4, 5, 6, 7, 8):
        yield dict(change=index)
    for shift in (1, 3, 128, 0xffffffff):
        yield dict(count=shift)


class Engine(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENGINE, 863, 'b2b00c07121c2130d597a4d73277fb61a693a79b5d86d5a467b5a32dbcd7e73b',
                         MENU, 0x4029fb, 575, '89f113db063a8b524c100243cdf0fc769983b3d4e57ed5f4e5a4fbcde404369e')
        assert digest(self.image[RACE-BASE:RACE-BASE+6396]) == (
            '608ad600c99240eb198126fa91de7667e88add24f2f04e2ed263f81c2375b03f')
        assert self.image[RACE-BASE+17:RACE-BASE+22] == b'\xe8'+words(ENGINE-RACE-22)
        assert self.image[NUMERIC-BASE:NUMERIC-BASE+16] == struct.pack('<dd', .1, .017453292519943334)

    def observe(self, code, c, verbose=False):
        e = self.mapped((), code)
        e.mem_map(HEAP, LIMIT-HEAP)
        e.mem_write(HEAP, b'\xa5' * (LIMIT-HEAP))
        e.mem_write(TOUCH, b'\x79'*4000)
        e.mem_write(NWORDS, words(c.get('start', 0)))
        e.mem_write(COUNT, words(0x132))
        for a in (*REG, COSINE):
            e.mem_write(a, words(a ^ 0x19985260))
        e.reg_write(UC_X86_REG_FPCW, c.get('cw', 0x37f))
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        if c.get('live'):
            e.reg_write(UC_X86_REG_FP7, (0xc000000000000000, 0x3fff))
            e.reg_write(UC_X86_REG_FPTAG, 0x3fff)
            e.reg_write(UC_X86_REG_FPSW, 7 << 11)
        events, calls, faults = [], [], []
        cursor = HEAP + 0x400

        def allocate(uc, addr, length, arg):
            nonlocal cursor
            sp = uc.reg_read(UC_X86_REG_ESP)
            pc, a, b = struct.unpack('<3I', uc.mem_read(sp, 12))
            index = len(calls)
            assert (a, b) == SIZES[index]
            result = cursor
            if index == c.get('fail'):
                result = 0
            elif index == c.get('cut'):
                result = LIMIT - c['prefix']
            elif not c.get('poison'):
                uc.mem_write(cursor, bytes(a*b))
            cursor += a*b + 64
            assert cursor < LIMIT-65536
            if index == 9:
                if 'change' in c:
                    uc.mem_write(REG[c['change']], words(0))
                if 'count' in c:
                    uc.mem_write(COUNT, words(c['count']))
            calls.append((a, b, result))
            events.append(('calloc', a, b, result))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x153fed22)
            uc.reg_write(UC_X86_REG_EDX, 0x973125aa)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, pc)

        def access(uc, kind, a, size, value, op):
            if BASE <= a < BASE+self.size or HEAP <= a < LIMIT:
                if op == 'r':
                    value = int.from_bytes(uc.mem_read(a, size), 'little')
                events.append((op, a, size, value & ((1 << (8*size))-1)))

        def fault(uc, kind, a, size, value, arg):
            faults.append((kind, a, size))
            return False

        e.hook_add(UC_HOOK_CODE, allocate, begin=ALLOC, end=ALLOC)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        e.hook_add(UC_HOOK_MEM_READ, access, 'r')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w')
        try:
            e.emu_start(ENGINE if code is None else CANDIDATE, STOP, count=400000)
        except UcError:
            if not faults:
                raise
        final = dict(faults=faults, calls=calls, image=memory_digest(e, BASE, self.size),
                     heap=memory_digest(e, HEAP, LIMIT-HEAP), words=read_word(e, NWORDS),
                     owned=read_word(e, COUNT), stack=read_word(e, STACK))
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            final['eax'] = e.reg_read(UC_X86_REG_EAX)
            final['fp'] = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
            if c.get('live'):
                final['prior'] = e.reg_read(UC_X86_REG_FP7)
            if code is None and 'fail' in c:
                assert final['eax'] == (calls[4][2] if c['fail'] == 2 else 0)
            if 'cw' in c:
                assert final['eax'] == calls[4][2]
                final['sine'] = memory_digest(e, calls[9][2], 8100*4)
                final['camera'] = bytes(e.mem_read(calls[4][2], 168)).hex()
        if not verbose:
            events = dict(count=len(events), first=events[:5], last=events[-5:],
                          sha256=digest(json.dumps(events, separators=(',', ':')).encode()))
        return dict(final=final, accesses=events)

    def compare(self, bodies):
        results = []
        for c in cases():
            ref = self.observe(None, c)
            assert self.observe(None, c) == ref
            outputs = {name: self.observe(code, c) for name, code in bodies.items()}
            results.append(row(json.dumps(c, sort_keys=True), ref, outputs))
        assert len(results) == len({r['case'] for r in results}) == 88
        assert sum(bool(r['original']['final']['faults']) for r in results) == 26
        return results
