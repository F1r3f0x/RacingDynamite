"""Compare signed sample envelopes and the raw loader against the Windows game."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, STOP, digest, execute, read_word, row, words

BUILD, RAW, GROUP, RECIP = 0x459580, 0x4586a0, 0x458e00, 0x458240
RAW_SHA = '9c1867bc2655ee824681485830513350f5f322955dc625c742c09823194156d6'
BANKS, MODE = 0x50f528, 0x47c040
PAGE, END = 0x710000, 0x716000
SAMPLE, BANK, LIST, STREAM = PAGE + 512, PAGE + 8192, PAGE + 9216, PAGE + 9600
DATA = SAMPLE + 96
LOADER = dict(__open=0x470e90, __filelength=0x4787c0, __close=0x46a9d0, _Audio_AllocSample=0x459360,
              _fopen=0x469390, _fread=0x469170, _fclose=0x469100, _Audio_FreeSample=0x459510,
              _Audio_BuildSampleEnvelope=BUILD, _Audio_StoreSample=0x459380)
SERVICES = {0x470e90: ('open', 2), 0x4787c0: ('length', 1), 0x46a9d0: ('close', 1),
            0x469390: ('stream', 2), 0x469170: ('read', 4), 0x469100: ('fclose', 1),
            0x469400: ('allocate', 1), 0x4693b0: ('free', 1), 0x46a1b0: ('first', 2),
            0x46a300: ('next', 2), 0x46a440: ('done', 1), 0x478a40: ('upper', 1)}


def samples(bits, count, flat=False):
    if flat:
        return bytes(count * (1 if bits == 8 else 2))
    if bits == 8:
        return bytes((i * i + 103 * i + 63) % 256 for i in range(count))
    return struct.pack('<' + 'H' * count, *((i * 19579 + 16 * i * i) % 65536 for i in range(count)))


def reference(record, payload, bits, length):
    chunk = (length - 1) // 64
    fmt = 'b' if bits == 8 else 'h'
    data = [v for v, in struct.iter_unpack('<' + fmt, payload)]
    differences = [abs(a - b) for a, b in zip(data, data[1:])]
    scale = 256 if bits == 8 else 1
    bins = [sum(differences[i * chunk:(i + 1) * chunk]) * scale // chunk for i in range(64)]
    shift = max(0, max(bins).bit_length() - 8)
    assert record[16:80] == bytes(v >> shift for v in bins)
    assert record[88:96] == words(2**32 // chunk, 8 - shift)


class SampleOracle(OriginalImage):
    def __init__(self, root, envelope):
        self.envelope = envelope
        if envelope:
            super().__init__(root, BUILD, 288, 'f434ed34b4d62e6a8b2e2b1bf23172fdc858d0020ff0fba5e351ebcc2460af76',
                             RAW, 0x45877b, 294, RAW_SHA)
            self.targets, self.bindings = {'_Audio_ComputeReciprocal32': RECIP}, {}
        else:
            super().__init__(root, RAW, 294, RAW_SHA, GROUP, 0x4590a4, 832,
                             '71a02956737f12f0658f713c7f8dce6a6ba73e7356edf34d4efef80d1bd4bba4')
            self.targets, self.bindings = LOADER, {'_g_fileReadMode': MODE}
        assert self.image[MODE - BASE:MODE - BASE + 3] == b'rb\0'
        assert self.image[BANKS - BASE:BANKS - BASE + 32] == bytes(32)

    def observe(self, code, mode, bits=8, length=129):
        group = mode.startswith('group')
        raw = group or not self.envelope or mode == 'loader'
        args = (PAGE, 1, 2) if group else (PAGE, 1, 2, 3) if raw else (SAMPLE,)
        e = self.mapped(args, code, group or mode == 'loader')
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(PAGE, b'fixture\0' if group else b'3.RW8\0')
        e.mem_write(SAMPLE, b'\xa5' * 96)
        payload = samples(bits, max(0, length), mode == 'flat')
        if raw:
            if not group and mode != 'bank-fail':
                e.mem_write(BANKS + 4, words(BANK))
                e.mem_write(BANK + 8, words(LIST))
                if mode == 'replace':
                    e.mem_write(LIST + 12, words(PAGE + 10240))
        else:
            pointer = {'alias': SAMPLE + 16, 'fault': END - 7, 'null': 0}.get(mode, DATA)
            e.mem_write(SAMPLE, words(pointer, length))
            e.mem_write(SAMPLE + 80, words(bits))
            if pointer:
                e.mem_write(pointer, payload[:END - pointer])
        trace, divides = [], []
        allocations = 0

        def service(uc, address, size, data):
            nonlocal allocations
            name, n = SERVICES[address]
            sp = uc.reg_read(UC_X86_REG_ESP)
            params = struct.unpack('<' + 'I' * n, uc.mem_read(sp + 4, n * 4))
            trace.append((name, *params))
            result = 0
            if name == 'open':
                result = {'missing': -1, 'fd-zero': 0}.get(mode, 3)
            elif name == 'length':
                result = length
            elif name == 'allocate':
                allocations += 1
                result = [SAMPLE, BANK, LIST][allocations - 1]
                if mode == 'heap-fail' or (mode == 'bank-fail' and allocations == 2):
                    result = 0
            elif name == 'stream':
                result = 0 if mode == 'no-stream' else STREAM
            elif name == 'read':
                result = length - int(mode in ('short', 'group-short'))
                uc.mem_write(params[0], payload[:result])
            elif name == 'fclose':
                result = -1 if mode == 'bad-close' else 0
            elif name == 'first':
                uc.mem_write(params[1], bytes(20) + b'3.RW8\0')
                result = 7
            elif name == 'upper':
                result = params[0]  # The fixture suffix is already uppercase.
            elif name == 'next':
                result = -1
            uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

        def access(uc, kind, address, size, value, op):
            if not (PAGE <= address < END or BANKS <= address < BANKS + 32):
                return
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & ((1 << (size * 8)) - 1)))

        def reciprocal(uc, address, size, data):
            trace.append(('reciprocal', read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)))

        def divide(uc, vector, data):
            assert vector == 0
            divides.append(uc.reg_read(UC_X86_REG_EIP))
            uc.emu_stop()

        for address in SERVICES:
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        e.hook_add(UC_HOOK_CODE, reciprocal, begin=RECIP, end=RECIP)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        e.hook_add(UC_HOOK_INTR, divide)
        entry = GROUP if group else RAW if mode == 'loader' else CANDIDATE if code is not None else RAW if raw else BUILD
        if 0 <= length <= 64:
            e.emu_start(entry, STOP, count=100000)
            assert divides == [RECIP + 11]
            faults = []
        else:
            faults = execute(e, entry, args)
        result = None if faults or divides else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert bool(faults) == (mode in ('null', 'fault', 'heap-fail'))
            record = e.mem_read(SAMPLE, 96)
            if result == 1 and length > 64 and mode != 'alias':
                reference(record, payload, bits, length)
            if raw and result == 1:
                assert record[:16] == words(DATA, length, 0, length) and record[80:88] == words(8, 22050)
                assert read_word(e, LIST + 12) == SAMPLE
            if mode in ('loader', 'group', 'replace', 'normal', 'flat'):
                assert result == 1
            if mode in ('short', 'group-short'):
                assert result == 0 and [event[0] for event in trace[-2:]] == ['free', 'fclose']
            if mode in ('missing', 'no-stream', 'bank-fail', 'bad-close'):
                assert result == 0
            if mode == 'heap-fail':
                assert faults[0][1] == 0
            if mode == 'fd-zero':
                assert [event[0] for event in trace] == ['open', 'length', 'close']
        return dict(final=dict(faults=faults, divides=divides, result=result,
                               banks=e.mem_read(BANKS, 32).hex(), arena=digest(e.mem_read(PAGE, END - PAGE))),
                    accesses=trace)

    def compare(self, variants):
        cases = [('divide', 8, length) for length in (0, 1, 64)]
        if self.envelope:
            cases += [('normal', bits, length) for bits in (8, 16, 24) for length in (65, 128, 129, 449, 512)]
            cases += [(mode, bits) for mode in ('flat', 'fault', 'null', 'alias') for bits in (8, 16)]
            cases += [('negative', 8, -127), ('loader',)]
        else:
            cases += [(mode,) for mode in ('normal', 'replace', 'short', 'missing', 'fd-zero', 'bad-close',
                                           'no-stream', 'heap-fail', 'bank-fail', 'group', 'group-short')]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
