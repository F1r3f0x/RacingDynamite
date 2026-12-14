"""Compare the Windows patch and instrument loaders through directory dispatch."""
import itertools
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from audio_sample.contract import (BANK, BANKS, DATA, END, GROUP, LIST, LOADER, MODE, PAGE, RECIP,
                                   SAMPLE, SERVICES, STREAM, reference, samples)
from table_init.contract import BASE, CANDIDATE, OriginalImage, STACK, STOP, digest, execute, read_word, row, words

PAT, XI, MAGIC, SEEK = 0x4582b0, 0x4584d0, 0x4ba9b4, 0x469d40
SIGNATURE = b'GF1PATCH110\0'
GROUP_SHA = '71a02956737f12f0658f713c7f8dce6a6ba73e7356edf34d4efef80d1bd4bba4'
FORMATS = {
    PAT: (535, 'ec8a4fe87b3ce89b8165826ba3a3a2067f083bc74d7e803f1f2f30a2164c0720', 0x459069),
    XI: (461, 'b828bf8bb7a1b318670fbb1d7e3bd1e98945f24f235a3ebe0f17ec898f7a38d7', 0x4590df),
}


def decoded(payload, bits, pat, flags):
    width = bits // 8
    values = [int.from_bytes(payload[i:i + width], 'little') for i in range(0, len(payload) - width + 1, width)]
    if pat:
        if flags & 2:
            values = [value ^ (1 << (bits - 1)) for value in values]
    else:
        values = itertools.accumulate(values)
    return b''.join((value % (1 << bits)).to_bytes(width, 'little') for value in values)


class InstrumentOracle(OriginalImage):
    def __init__(self, root, pat):
        self.pat = pat
        self.entry = PAT if pat else XI
        size, sha, site = FORMATS[self.entry]
        super().__init__(root, self.entry, size, sha, GROUP, site, 832, GROUP_SHA)
        self.targets = {k: v for k, v in LOADER.items() if not k.startswith('__')}
        self.bindings = {'_g_fileReadMode': MODE}
        self.services = dict(SERVICES)
        if pat:
            self.bindings['_g_soundExtensionGusPat'] = MAGIC
            self.targets['_Audio_ConvertSampleSign'] = 0x459530
        else:
            self.targets['_fseek'] = SEEK
            self.services[SEEK] = ('seek', 3)
        assert self.image[MAGIC - BASE:MAGIC - BASE + 16] == SIGNATURE + b'.XI\0'
        assert self.image[MODE - BASE:MODE - BASE + 3] == b'rb\0'
        assert self.image[BANKS - BASE:BANKS - BASE + 32] == bytes(32)

    def observe(self, code, mode, flags=0, start=5, span=17, count=129):
        group = mode.startswith('group')
        args = (PAGE, 1, 2) if group else (PAGE, 1, 2, 3)
        e = self.mapped(args, code, group)
        e.mem_map(PAGE, END - PAGE)
        filename = b'3.PAT\0' if self.pat else b'3.XI\0'
        e.mem_write(PAGE, b'fixture\0' if group else filename)
        e.mem_write(SAMPLE, b'\xa5' * 96)
        if not group and mode != 'bank-fail':
            e.mem_write(BANKS + 4, words(BANK))
            e.mem_write(BANK + 8, words(LIST))
            if mode == 'replace':
                e.mem_write(LIST + 12, words(PAGE + 10240))

        bits = 16 if flags & (1 if self.pat else 16) else 8
        payload = samples(bits, count) + (b'\x87' if mode == 'odd' else b'')
        size = len(payload)
        header = bytearray([0x5a] * (335 if self.pat else 40))
        if self.pat:
            header[:12] = SIGNATURE
            if mode == 'bad-magic':
                header[0] ^= 32
            if mode == 'bad-nul':
                header[11] = 1
            header[247:259] = words(size, start, start + span)
            header[259:261] = struct.pack('<H', 48000)
            header[294] = flags
        else:
            header[:12] = words(size, start, span)
            header[14] = flags
        trace, divides = [], []
        allocations = 0

        def service(uc, address, width, data):
            nonlocal allocations
            name, n = self.services[address]
            sp = uc.reg_read(UC_X86_REG_ESP)
            params = struct.unpack('<' + 'I' * n, uc.mem_read(sp + 4, n * 4))
            result = 0
            if name == 'read' and params[1] != 1:
                # Compare private destinations by role, retaining size, count and stream.
                assert STACK - 2048 <= params[0] <= STACK - len(header)
                assert params[1:] == (len(header), 1, STREAM)
                trace.append(('header', *params[1:]))
                result = int(mode != 'header-short')
                uc.mem_write(params[0], bytes(header if result else header[:-1]))
            else:
                trace.append((name, *params))
                if name == 'stream':
                    result = 0 if mode == 'missing' else STREAM
                    if mode == 'snapshot':
                        uc.mem_write(MAGIC, b'x')
                elif name == 'seek':
                    assert params == (STREAM, 298, 0)
                    result = -1 if mode == 'seek-fail' else 0
                elif name == 'allocate':
                    allocations += 1
                    result = [SAMPLE, BANK, LIST][allocations - 1]
                    if mode == 'heap-fail' or (mode == 'bank-fail' and allocations == 2):
                        result = 0
                elif name == 'read':
                    assert params == (DATA, 1, size, STREAM)
                    result = size - int(mode in ('short', 'group-short'))
                    if result:
                        uc.mem_write(DATA, payload[:result])
                elif name == 'fclose':
                    result = -1 if mode == 'bad-close' else 0
                elif name == 'first':
                    uc.mem_write(params[1], bytes(20) + filename)
                    result = 7
                elif name == 'upper':
                    result = params[0]
                elif name == 'next':
                    result = -1
            uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

        def access(uc, kind, address, width, value, op):
            if not (PAGE <= address < END or BANKS <= address < BANKS + 32 or MAGIC <= address < MAGIC + 12):
                return
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, width), 'little')
            trace.append((op, address, width, value & ((1 << (width * 8)) - 1)))

        def divide(uc, vector, data):
            assert vector == 0
            divides.append(uc.reg_read(UC_X86_REG_EIP))
            uc.emu_stop()

        for address in self.services:
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        e.hook_add(UC_HOOK_INTR, divide)
        entry = GROUP if group else CANDIDATE if code is not None else self.entry
        if mode == 'divide':
            e.emu_start(entry, STOP, count=100000)
            assert divides == [RECIP + 11]
            faults = []
        else:
            faults = execute(e, entry, args)
        result = None if faults or divides else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            if mode == 'heap-fail':
                assert faults[0][1] == 0
            elif mode == 'divide':
                assert read_word(e, SAMPLE + 4) == count
            elif mode in ('bad-magic', 'bad-nul', 'header-short', 'seek-fail', 'short', 'group-short',
                          'bad-close', 'bank-fail', 'missing'):
                assert result == 0
                if mode in ('short', 'group-short'):
                    assert [event[0] for event in trace[-2:]] == ['free', 'fclose']
            else:
                assert result == 1 and read_word(e, LIST + 12) == SAMPLE
                record = e.mem_read(SAMPLE, 96)
                start, span = int(start * 8 / bits), int(span * 8 / bits)
                assert record[:16] == words(DATA, count, start, span or count - start)
                assert record[80:88] == words(bits, 48000 if self.pat else 22050)
                expected = decoded(payload, bits, self.pat, flags)
                assert e.mem_read(DATA, size) == expected + payload[len(expected):]
                reference(record, expected, bits, count)
        return dict(final=dict(faults=faults, divides=divides, result=result,
                               banks=e.mem_read(BANKS, 32).hex(), arena=digest(e.mem_read(PAGE, END - PAGE))),
                    accesses=trace)

    def compare(self, variants):
        wide = 3 if self.pat else 16
        cases = [('normal', flag) for flag in ((0, 1, 2, 3, 252, 255) if self.pat else (0, 16, 239, 255))]
        cases += [(mode, wide) for mode in ('odd', 'replace', 'short', 'header-short', 'missing', 'bad-close',
                                            'heap-fail', 'bank-fail', 'group', 'group-short')]
        cases += [('loop', flag, start, span) for flag in (0, wide)
                  for start, span in ((5, 0), (-7, -3), (9, 1), (0x7ffffffe, 133))]
        cases += [('divide', flag, 1, 0, count) for flag in (0, wide) for count in (0, 64)]
        cases += [('bad-magic',), ('bad-nul',), ('snapshot',)] if self.pat else [('seek-fail',)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
