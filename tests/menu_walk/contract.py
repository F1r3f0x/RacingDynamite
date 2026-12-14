"""Exercise background list publication and traversal, including both pause passes."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

WALK, NODE, PAUSE, SECOND = 0x401190, 0x4011c0, 0x4383b0, 0x4385a7
WALK_SHA = '1f6bca41ea6d020185f5429ec6d0b32b34beaf770df1268bc2a04e15bc0e5919'
PAUSE_SHA = 'cdd008492d4fd90fb00d1920ded238b59f37e9e07408cdbe5956db87dcbb27e4'
PAGE, END, SRC, DST, SHADES = 0x710000, 0x740000, 0x711000, 0x71c000, 0x730000
PITCH, SURFACE, MAP, TAIL = 0x4bcc40, 0x4bcc44, 0x4bcc48, 0x4bcd4c
BUFFER, SPAN, HEAD, FRAME = 0x4bcd50, 0x4bcd58, 0x47c030, 0x563db0
ALLOC, FREE, CONFIGURE, FORMAT = 0x4692c0, 0x4693b0, 0x456cc0, 0x4695c0
TILES = bytes((i + 11) % 256 if i % 7 else 0 for i in range(0x9358))


class WalkOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, WALK, 48, WALK_SHA, PAUSE, 0x43851b, 1228, PAUSE_SHA)
        assert self.image[SECOND - BASE:SECOND - BASE + 5] == b'\xe8' + words(WALK - SECOND - 5)
        assert self.image[HEAD - BASE:HEAD - BASE + 16] == words(0) + b'MenuBkg.dat\0'
        assert self.image[PITCH - BASE:MAP - BASE] == words(0, 0)
        self.targets = dict(_Menu_DrawBackgroundNode=NODE)
        self.bindings = dict(_g_menuBackgroundStorage=HEAD, _g_menuDrawPitch=PITCH,
                             _g_menuDrawSurface=SURFACE)

    def observe(self, code, mode, count, pitch):
        caller = mode == 'pause'
        dst = DST + (32000 if pitch < 0 else 0)
        args = () if caller else (dst, pitch)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(SRC, TILES)
        e.mem_write(MAP, bytes((i + 37) % 256 for i in range(256)))
        e.mem_write(TAIL, words(HEAD, SRC))
        e.mem_write(HEAD, words(PAGE if count else 0))
        for i in range(count):
            address = PAGE + 32 * i
            successor = address + 32 if i + 1 < count else 0
            e.mem_write(address, words(30 + 4*i, 80 - 2*i, i, 0, i % 2, successor))
        if caller:
            if code is not None:
                e.mem_write(SECOND + 1, words(CANDIDATE - SECOND - 5))
            e.mem_write(0x563d40, words(DST - 0x25800))
            e.mem_write(0x553000, words(320))
            e.mem_write(0x563c10, words(200))
            e.mem_write(0x5dfe64, words(SHADES))
            e.mem_write(SHADES, bytes(i >> 8 for i in range(65536)))
            e.mem_write(0x527f6c, words(1))
            e.mem_write(0x639933, words(0))
            e.mem_write(0x639497, words(0))
            e.mem_write(0x552fd0, words(*([0] * 8)))
            e.mem_write(0x63f2e0, words(1, 0, 1))

        trace, calls, freed = [], [], []
        writes = bytearray()
        allocated = 0

        def control(uc, address, size, data):
            nonlocal allocated
            stack = uc.reg_read(UC_X86_REG_ESP)
            arg = read_word(uc, stack + 4)
            result = 0
            if address == NODE:
                trace.append(('node', arg, len(writes), read_word(uc, SURFACE), read_word(uc, PITCH)))
                calls.append(arg)
                if mode == 'skip' and len(calls) == 1:
                    uc.mem_write(PAGE + 20, words(PAGE + 64))
                if mode == 'stop' and len(calls) == 1:
                    uc.mem_write(PAGE + 20, words(0))
                return
            if address == ALLOC:
                assert (arg, read_word(uc, stack + 8)) == (24, 1)
                result = PAGE + allocated * 32
                allocated += 1
            if address == FREE:
                freed.append(arg)
            if address == FORMAT:
                uc.mem_write(arg, b'\0')
            trace.append(('service', address, None if address == FORMAT else arg, len(writes)))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ESP, stack + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, stack))

        def access(uc, kind, address, size, value, op):
            if op == 'write':
                writes.extend(words(address, size, value))
            if address in (HEAD, PITCH, SURFACE) or PAGE <= address < PAGE + 256:
                trace.append((op, address, size, value & 0xffffffff if op == 'write'
                              else read_word(uc, address), len(writes)))
            if mode == 'head' and op == 'write' and address == SURFACE:
                uc.mem_write(HEAD, words(PAGE + 64))

        for address in (NODE, ALLOC, FREE, CONFIGURE, FORMAT):
            e.hook_add(UC_HOOK_CODE, control, begin=address, end=address)
        for lo, hi in ((HEAD, HEAD), (PITCH, SPAN), (PAGE, END - 1), (FRAME, FRAME + 63999)):
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=lo, end=hi)
        for lo, hi in ((HEAD, HEAD), (PAGE, PAGE + 255)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
        start = PAUSE if caller else WALK if code is None else CANDIDATE
        faults = execute(e, start, args)
        if code is None:
            assert not faults
            if caller:
                assert allocated == 5 and calls == [PAGE + i * 32 for i in range(5)]
                assert freed == calls[:4][::-1] + calls[4:]
                assert read_word(e, HEAD) == 0 and read_word(e, TAIL) == HEAD
                assert e.mem_read(FRAME + 50 * 320, 32000) == e.mem_read(DST, 32000)
            else:
                indices = {'skip': [0, 2], 'stop': [0]}.get(mode, range(count))
                assert calls == [PAGE + i * 32 for i in indices]
                assert [t[1] for t in trace[:3]] == [HEAD, SURFACE, PITCH]
            assert e.mem_read(PITCH, 8) == words(pitch, dst)
        return dict(final=dict(faults=faults, head=read_word(e, HEAD), calls=calls, freed=freed,
                               arena=digest(e.mem_read(PAGE, END - PAGE)),
                               frame=digest(e.mem_read(FRAME, 64000)),
                               globals=e.mem_read(PITCH, SPAN + 4 - PITCH).hex()),
                    accesses=dict(events=trace, writes=digest(writes)))

    def compare(self, variants):
        cases = [('list', n, pitch) for n in (0, 1, 2, 4) for pitch in (-160, 0, 160, 320)]
        cases += [(mode, 3, 160) for mode in ('skip', 'stop', 'head')]
        cases.append(('pause', 0, 320))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
