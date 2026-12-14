"""Compare mixer state, scratch reads and writes, PCM output, faults and caller ABI."""
from itertools import product
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import (BASE, CANDIDATE, OriginalImage, STACK, digest,
                                 execute, read_word, row, words)

CLEAR, OUTPUT, POOL = 0x4660a0, 0x466150, 0x465f20
CALL1, CALL2 = 0x465f5f, 0x465f83
LEFT, RIGHT, SURROUND = 0x520410, 0x5203d0, 0x5203ec
POINTERS = (0x5203dc, 0x520414, 0x5203e0)
FLAGS = (LEFT, RIGHT, SURROUND)
COUNT, WIDTH, STEREO, SIGN = 0x5203d4, 0x520408, 0x5203f0, 0x520404
SHARED = dict(zip(('_g_mixerMonoOrLeftBuffer', '_g_mixerRightBuffer', '_g_mixerSurroundBuffer',
                   '_g_mixerLeftClearFlag', '_g_mixerRightClearFlag', '_g_mixerSurroundClearFlag'),
                  POINTERS + FLAGS))
PAGE, END = 0x710000, 0x714000
BUFFERS = (PAGE + 128, PAGE + 256, PAGE + 384)
DST, LOCK, VOICES = PAGE + 512, PAGE + 704, PAGE + 1024
SAMPLES = (0x7fff, 0xffff, 0x8000, 0x00ff, 0x0100, 0x7f00, 0, 0x1234)


def pack(values):
    return struct.pack('<' + 'H' * len(values), *values)


class MixerOracle(OriginalImage):
    def __init__(self, root, symbol):
        self.clear = symbol == 'ClearMixerScratchBuffers'
        if self.clear:
            self.entry, size, call = CLEAR, 166, 0x465f42
            fingerprint = 'a79bff3049045883b2b9a738067a92d1565bda20c6cf503755f609a41b2a78e6'
            self.bindings = dict(SHARED, _g_mixerSamplesPerTick=COUNT)
        else:
            assert symbol == 'ConvertScratchToOutput'
            self.entry, size, call = OUTPUT, 4036, CALL1
            fingerprint = '5b498641b0c8c6aa0f03cf21a8ac109dc8ccca87b75f665aee38376a027c45cd'
            self.bindings = dict(SHARED, _g_mixerBitsPerSample=WIDTH,
                                 _g_mixerFormatFlags=STEREO, _g_mixerOutputBufferBytes=SIGN)
        super().__init__(root, self.entry, size, fingerprint, POOL, call, 122,
                         '64535bdfe35463d1b48916a109d5ed4797ea169f9705510d3cb2959d263c2e83')
        assert self.image[CALL2 - BASE:CALL2 - BASE + 5] == b'\xe8' + words(OUTPUT - CALL2 - 5)
        assert self.image[RIGHT - BASE:RIGHT - BASE + 72] == bytes(72)

    def observe(self, code, mode, mask=7, bits=16, stereo=1, signed=0, count=5):
        caller = mode in ('split', 'single', 'voice')
        destination = {'overlap': BUFFERS[0] + 2, 'live-sign': SIGN, 'live-width': WIDTH, 'live-stereo': STEREO,
                       'bad-dst': END - 4, 'bad-tail': END - 2}.get(mode, DST)
        offset = {'shift': 2, 'wrap': 0x80000001}.get(mode, 0)
        args = (LOCK, VOICES) if caller else () if self.clear else (destination, count, offset)
        e = self.mapped(args, code, caller)
        if caller and not self.clear and code is not None:
            e.mem_write(CALL2 + 1, words(CANDIDATE - CALL2 - 5))
        e.mem_map((STACK & ~4095) - 4096, 4096)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(DST - 4, b'\xa5' * 80)
        e.mem_write(COUNT, words(count))
        e.mem_write(WIDTH, words(bits))
        e.mem_write(STEREO, bytes([stereo]))
        e.mem_write(SIGN, words(signed))
        sources = []
        for i, base in enumerate(BUFFERS):
            data = SAMPLES[i:] + SAMPLES[:i]
            sources.append(data)
            pointer = base + int(mode == 'unaligned')
            e.mem_write(pointer, pack(data))
            if mode == 'bad-' + str(i):
                pointer = END - 2
            if mode == 'alias-count' and i == 0:
                pointer = COUNT
            if mode == 'alias-flag' and i == 0:
                pointer = RIGHT
            if mode == 'shared':
                pointer = BUFFERS[0]
            e.mem_write(POINTERS[i], words(pointer))
            e.mem_write(FLAGS[i], words(0 if mask & (4 >> i) else 1))
        if mode == 'invalid':
            e.mem_write(LEFT, words(2))
        if mode == 'wrapped-flag':
            e.mem_write(LEFT, words(0x40000000))
        if mode == 'live-sign':
            for base, value in zip(BUFFERS, (0, 0x8001, 0x8000)):
                e.mem_write(base, pack([value]))
        if mode == 'live-width':
            for base, value in zip(BUFFERS, (0, 0x8008, 0x8000)):
                e.mem_write(base, pack([value]))
        if mode == 'live-stereo':
            for base, value in zip(BUFFERS, (0, 0x8000, 0x8001)):
                e.mem_write(base, pack([value]))
        if caller:
            e.mem_write(LOCK, words(DST, 0 if mode == 'single' else DST + 32, 2, 3))
            e.mem_write(VOICES + 0x2808, words(64))
            if mode == 'voice':
                voice, sample, data, table = VOICES + 4, PAGE + 0x3000, PAGE + 0x3100, PAGE + 0x3200
                e.mem_write(VOICES, words(voice))
                e.mem_write(voice, words(sample, 0, 0, 1, 22050))
                e.mem_write(sample, words(data, 8))
                e.mem_write(data, bytes(range(8)))
                e.mem_write(table, pack(SAMPLES))
                e.mem_write(0x5203f4, words(1, table, 22050))
        trace = []
        calls = 0
        changes = {'short': (COUNT, 1), 'grow': (COUNT, 7), 'redirect': (POINTERS[0], DST),
                   'skip-right': (RIGHT, 9)}

        def access(uc, kind, address, size, value, op):
            if not (PAGE <= address < END or RIGHT <= address < RIGHT + 72):
                return
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            elif address == BUFFERS[0] and mode in changes:
                cell, replacement = changes[mode]
                uc.mem_write(cell, words(replacement))
            trace.append((op, address, size, value & ((1 << (8 * size)) - 1)))

        def dispatch(uc, address, size, data):
            nonlocal calls
            calls += 1
            trace.append(('enter',))

        target = self.entry if code is None else CANDIDATE
        e.hook_add(UC_HOOK_CODE, dispatch, begin=target, end=target)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        faults = execute(e, POOL if caller else target, args)
        result = e.reg_read(UC_X86_REG_EAX) if (caller or not self.clear) and not faults else None
        if code is None:
            assert calls == (2 if caller and not self.clear and mode != 'single' else 1)
            assert bool(faults) == mode.startswith('bad-')
            if self.clear and mode == 'short':
                assert read_word(e, COUNT) == 1 and e.mem_read(BUFFERS[0], 4) == pack([0, 0xffff])
            if self.clear and mode == 'redirect':
                assert e.mem_read(DST, 10) == b'\xa5\xa5' + bytes(8)
            if caller:
                assert result == 1
                if mode == 'voice':
                    assert e.mem_read(DST, 8) == pack([v ^ 0x8000 for v in SAMPLES[:2] for _ in range(2)])
                    assert e.mem_read(DST + 32, 12) == pack([v ^ 0x8000 for v in SAMPLES[2:5] for _ in range(2)])
            elif self.clear and mode == 'plain':
                for i, base in enumerate(BUFFERS):
                    assert read_word(e, FLAGS[i]) == 1
                    assert e.mem_read(base, 10) == (bytes(10) if mask & (4 >> i) else pack(sources[i][:5]))
            elif mode == 'live-sign':
                assert read_word(e, SIGN) == 0x80008001
            elif mode == 'live-width':
                # Stereo unsigned words set width to 8, then bytes replace the low half.
                assert read_word(e, WIDTH) == 0
            elif mode == 'live-stereo':
                # First output changes the format to mono. The mono sum is 0x8001.
                assert read_word(e, STEREO) == 0x00018001
            elif not self.clear and mode == 'invalid':
                assert result == int(bits not in (8, 16) or stereo > 1 or signed > 1)
                assert e.mem_read(DST, 16) == b'\xa5' * 16
            elif not self.clear and mode == 'plain':
                # Independent arithmetic check for all 64 normal mixer routes.
                expected = bytearray()
                for common, first, second in zip(*(data[:count] for data in sources)):
                    a = common if mask & 4 else 0
                    b = first if mask & 2 else 0
                    c = second if mask & 1 else 0
                    for sample in ((a + b, a + c) if stereo else (a + b + c,)):
                        biased = (sample + (0 if signed else 32768)) % 65536
                        expected.extend(pack([biased]) if bits == 16 else bytes([biased // 256]))
                assert result == 1 and e.mem_read(DST, len(expected)) == expected
        return dict(final=dict(faults=faults, calls=calls, result=result,
                               state=e.mem_read(RIGHT, 72).hex(), arena=digest(e.mem_read(PAGE, END - PAGE))),
                    accesses=trace)

    def compare(self, variants):
        modes = [('single',), ('split',), ('voice',), ('shared',), ('unaligned',), ('invalid',),
                 ('wrapped-flag',), ('zero', 7, 16, 1, 1, 0), ('negative', 7, 8, 0, 0, -1)]
        modes += [('bad-' + str(i),) for i in range(3)]
        if self.clear:
            modes += [('plain', mask) for mask in range(8)]
            modes += [(mode,) for mode in ('short', 'grow', 'redirect', 'skip-right', 'alias-count')]
            modes += [('alias-flag', 5, 16, 1, 0, 1)]
        else:
            for bits, stereo, signed in product((8, 16), range(2), range(2)):
                modes += [('plain', mask, bits, stereo, signed) for mask in range(8)]
                modes += [('overlap', 5, bits, stereo, signed), ('bad-dst', 7, bits, stereo, signed),
                          ('invalid', 7, bits, stereo, signed)]
            modes += [('shift',), ('wrap',), ('bad-tail', 0, 16, 0, 0),
                      ('live-sign', 7, 16, 1, 0, 1), ('invalid', 7, 24), ('invalid', 7, 16, 2),
                      ('invalid', 7, 8, 0, 2)]
            modes += [('live-width', 7, 16, 1, 0, 1), ('live-stereo', 7, 16, 1, 0, 1)]
            modes += [('bad-dst', 0, bits, 0, sign, 7) for bits, sign in product((8, 16), range(2))]
            modes += [('silence', 0, 8, 0, 0, i) for i in range(1, 9)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in modes]


VOICE, MIX, ADVANCE = 0x467180, 0x465dd0, 0x465d90
LIVE, DIVISOR, BINDING = 0x5203f4, 0x5203e8, 0x5203f8


class VoiceOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, VOICE, 189, '87a2693cb4d54096f38794849085a9aee6568f8eab73e34e727a609a2e8f286b',
                         POOL, 0x465f4a, 122, '64535bdfe35463d1b48916a109d5ed4797ea169f9705510d3cb2959d263c2e83')
        self.bindings = dict(_g_mixerMaxVoices=LIVE, _g_mixerSamplesPerTick=COUNT,
                             _g_mixerMonoOrLeftBuffer=POINTERS[0], _g_mixerBinding=BINDING,
                             _g_mixerLeftClearFlag=LEFT, _g_mixerStepDivisor=DIVISOR)
        self.targets = dict(_Audio_AdvanceVoiceCursor=ADVANCE, _Audio_MixVoiceIntoBuffer=MIX)

    def observe(self, code, mode):
        caller = mode in ('pool', 'pool-empty', 'pool-virtual')
        first, second = VOICES + 4, VOICES + 40
        head = 0 if mode in ('empty', 'pool-empty') else first
        args = (LOCK, VOICES) if caller else (head,)
        e = self.mapped(args, code, caller)
        e.mem_map((STACK & ~4095) - 4096, 4096)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(LOCK, words(DST, DST + 32, 2, 3))
        e.mem_write(VOICES + 0x2808, words(64))
        e.mem_write(VOICES, words(head))
        sample, data, table = PAGE + 0x3000, PAGE + 0x3100, PAGE + 0x3200
        e.mem_write(sample, words(data, 8, 2, 3))
        e.mem_write(data, bytes(range(8)))
        e.mem_write(table, pack(SAMPLES))
        limit = {'empty': 2, 'virtual': 0, 'pool-virtual': 0, 'negative': -1, 'two': 2, 'early': 2,
                 'shrink': 2, 'wrap': 0, 'exhaust': 0, 'carry': 0, 'bad-virtual': 0}.get(mode, 1)
        e.mem_write(LIVE, words(limit, table, 22050, 64))
        e.mem_write(DIVISOR, words(22050 * 32))
        e.mem_write(COUNT, words(5))
        e.mem_write(WIDTH, words(16))
        e.mem_write(STEREO, bytes([1]))
        for cell, base, flag in zip(POINTERS, BUFFERS, FLAGS):
            e.mem_write(cell, words(base))
            e.mem_write(flag, words(1))
        position = 8 if mode == 'past' else 0
        frequency = 0 if mode == 'stopped' else 22050
        loops = {'wrap': 4, 'exhaust': 1}.get(mode, 0)
        link = second if mode in ('mixed', 'stopped', 'past', 'two', 'shrink', 'unlink', 'grow') else 0
        info = 0 if mode in ('bad-live', 'bad-virtual') else sample
        e.mem_write(first, words(info, position, 0, 1, frequency, loops, 0, 0, link))
        e.mem_write(second, words(sample, 0, 0, 1, 22050, 3))
        if mode == 'carry':
            e.mem_write(DIVISOR, words(3))
            e.mem_write(first + 8, words(0xc0000000, 1, 1))
        if mode == 'bad-output':
            e.mem_write(POINTERS[0], words(END))
        trace = []

        def access(uc, kind, address, size, value, op):
            if not (PAGE <= address < END or RIGHT <= address < RIGHT + 72 or 0x4bb06c <= address < 0x4bb08c):
                return
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            elif address == LEFT:
                if mode in ('shrink', 'grow'):
                    uc.mem_write(LIVE, words(1 if mode == 'shrink' else 2))
                if mode == 'unlink':
                    uc.mem_write(first + 32, words(0))
            trace.append((op, address, size, value & ((1 << (8 * size)) - 1)))

        def child(uc, address, size, data):
            trace.append(('call', address, uc.mem_read(uc.reg_read(UC_X86_REG_ESP) + 4, 16).hex()))

        for callee in (MIX, ADVANCE):
            e.hook_add(UC_HOOK_CODE, child, begin=callee, end=callee)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        target = VOICE if code is None else CANDIDATE
        faults = execute(e, POOL if caller else target, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert bool(faults) == mode.startswith('bad-')
            assert faults or result == 1
            if mode in ('stopped', 'past', 'shrink'):
                assert [t[1] for t in trace if t[0] == 'call'][-1] == ADVANCE
                assert read_word(e, second + 4) == 2
            if mode == 'wrap':
                assert read_word(e, first + 4) == 2 and read_word(e, first + 20) == 2
            if mode == 'exhaust':
                assert read_word(e, first + 4) == 5 and read_word(e, first + 20) == 0
            if mode == 'carry':
                assert read_word(e, first + 4) == 86 and read_word(e, first + 8) == 0x15555550
            if mode == 'pool':
                assert read_word(e, LEFT) == 0 and e.mem_read(BUFFERS[0], 10) == pack(SAMPLES[:5])
        return dict(final=dict(faults=faults, result=result, state=e.mem_read(RIGHT, 72).hex(),
                               scratch=e.mem_read(0x4bb06c, 32).hex(), arena=digest(e.mem_read(PAGE, END - PAGE))),
                    accesses=trace)

    def compare(self, variants):
        modes = ('empty', 'early', 'live', 'stopped', 'past', 'virtual', 'negative', 'two', 'mixed',
                 'shrink', 'grow', 'unlink', 'carry', 'wrap', 'exhaust', 'bad-live', 'bad-virtual',
                 'bad-output', 'pool', 'pool-empty', 'pool-virtual')
        return [row(mode, self.observe(None, mode),
                    {key: self.observe(code, mode) for key, code in variants.items()})
                for mode in modes]


class SortOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, 0x467240, 390, '3f69eda533c0053be4016d8eb697e77896773c019082c84ae99a4aa513e679d5',
                         POOL, 0x465f3a, 122, '64535bdfe35463d1b48916a109d5ed4797ea169f9705510d3cb2959d263c2e83')
        self.bindings = dict(_g_mixerMaxVoices=LIVE)
        self.targets = dict(_Audio_MulHighU32=0x465dc0)

    def observe(self, code, mode, limit, levels):
        caller = mode == 'pool'
        args = (LOCK, VOICES) if caller else (VOICES,)
        e = self.mapped(args, code, caller)
        e.mem_map((STACK & ~4095) - 4096, 4096)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(LIVE, words(limit))
        nodes = [VOICES + 4 + 36 * i for i in range(len(levels))]
        e.mem_write(VOICES, words(nodes[0] if nodes else 0))
        sample, data, table = PAGE + 0x3000, PAGE + 0x3100, PAGE + 0x3200
        e.mem_write(sample, words(data, 8, 2, 3))
        e.mem_write(sample + 16, bytes(range(64)))
        e.mem_write(sample + 88, words(0x80000000, 0x12340020))
        for i, (node, value) in enumerate(zip(nodes, levels)):
            position, frequency, volume, bias = value * 2, 256, 1024, 0
            if mode == 'wrapped':
                volume = 0x7fffffff
                frequency = 0x7fffffff
                bias = 0x8000
            following = nodes[i + 1] if i + 1 < len(nodes) else 0
            e.mem_write(node, words(sample, position, 0, volume, frequency, 0, bias, 0, following))
        if mode == 'bad-sample':
            e.mem_write(nodes[-1], words(0))
        if caller:
            e.mem_write(LOCK, words(DST, DST + 32, 2, 3))
            e.mem_write(VOICES + 0x2808, words(64))
            e.mem_write(data, bytes(range(8)))
            e.mem_write(table, pack(SAMPLES))
            e.mem_write(BINDING, words(table, 256))
            e.mem_write(DIVISOR, words(256 * 32))
            e.mem_write(COUNT, words(5))
            e.mem_write(WIDTH, words(16))
            e.mem_write(STEREO, bytes([1]))
            for cell, base in zip(POINTERS, BUFFERS):
                e.mem_write(cell, words(base))
        trace = []
        scans = 0

        def access(uc, kind, address, size, value, op):
            nonlocal scans
            if not (PAGE <= address < END or RIGHT <= address < RIGHT + 72):
                return
            if op == 'read':
                if address == LIVE:
                    scans += 1
                    if mode == 'shrink' and scans == 3:
                        uc.mem_write(LIVE, words(1))
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & ((1 << (8 * size)) - 1)))

        def product_call(uc, address, size, data):
            trace.append(('product', uc.mem_read(uc.reg_read(UC_X86_REG_ESP) + 4, 8).hex()))

        e.hook_add(UC_HOOK_CODE, product_call, begin=0x465dc0, end=0x465dc0)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        target = 0x467240 if code is None else CANDIDATE
        faults = execute(e, POOL if caller else target, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert bool(faults) == (mode == 'bad-sample')
            assert faults or result == 1
            if mode == 'full':
                assert read_word(e, VOICES) == nodes[2]
                assert read_word(e, nodes[2] + 32) == nodes[255]
                assert read_word(e, nodes[1] + 32) == 9 * 128
            if mode in ('pool', 'adjacent', 'ties', 'shrink'):
                assert read_word(e, VOICES) == nodes[1]
            if mode == 'nonadjacent':
                assert read_word(e, nodes[0] + 32) == nodes[3]
                assert read_word(e, nodes[3] + 32) == nodes[2]
                assert read_word(e, nodes[2] + 32) == nodes[1]
                assert read_word(e, nodes[1] + 32) == 0
        return dict(final=dict(faults=faults, result=result, state=e.mem_read(RIGHT, 72).hex(),
                               arena=digest(e.mem_read(PAGE, END - PAGE))), accesses=trace)

    def compare(self, variants):
        modes = [('empty', 0, []), ('one', 1, [1]), ('equal', 2, [1, 2]), ('extra', 3, [1, 4]),
                 ('negative', -1, [2, 1]), ('zero', 0, [1, 3]), ('adjacent', 1, [1, 5]),
                 ('nonadjacent', 2, [9, 1, 3, 7]), ('ties', 1, [1, 4, 4]), ('same', 2, [1] * 4),
                 ('repeat', 3, [1, 3, 2, 9, 8, 7]), ('wrapped', 1, [1, 3, 5]),
                 ('shrink', 2, [1, 6, 3]), ('bad-sample', 1, [1, 2]), ('pool', 1, [0, 1]),
                 ('almost-full', 2, [11, 1, 9] + [0] * 251 + [7]),
                 ('full', 2, [11, 1, 9] + [0] * 252 + [7])]
        return [row(mode, self.observe(None, mode, limit, levels),
                    {key: self.observe(code, mode, limit, levels) for key, code in variants.items()})
                for mode, limit, levels in modes]
