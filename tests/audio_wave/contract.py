"""Replay RIFF chunk parsing, decoded samples and cleanup through the Windows caller."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from audio_sample.contract import (BANK, BANKS, DATA, END, GROUP, LIST, LOADER, MODE, PAGE, RECIP,
                                   SAMPLE, SERVICES, STREAM, reference, samples)
from table_init.contract import BASE, CANDIDATE, OriginalImage, STACK, STOP, digest, execute, read_word, row, words

WAVE, SEEK, SECOND = 0x4587d0, 0x469d40, PAGE + 3072
WAVE_SHA = '1ca4881c231457b8c317fbd4724987e8cb6cbd9320598dc86443e57a0c4e2b87'
GROUP_SHA = '71a02956737f12f0658f713c7f8dce6a6ba73e7356edf34d4efef80d1bd4bba4'


def chunk(key, payload, size=None):
    return key + words(len(payload) if size is None else size) + payload + b'\xcd' * (len(payload) % 2)


def wave(mode, bits, count, start, end):
    width = ((bits + 7) & 248) // 8
    payload = samples(8, count * (width or 1))
    header = struct.pack('<HHIIHH', 3 if mode == 'compressed' else 1, 2 if mode == 'stereo' else 1,
                         44100, 1, 57, bits)
    fmt = chunk(b'fmt ', header)
    data = chunk(b'data', payload)
    sampler = words(*([0] * 7), int(mode != 'no-loops'), 0, 1, 2, start, end)
    smpl = chunk(b'smpl', sampler)
    fact = chunk(b'fact', words(999))
    extra = chunk(b'JUNK', b'\x07\x08\x09')
    variants = {
        'no-format': data, 'no-data': fmt, 'empty': b'', 'data-first': data + fmt,
        'twice': fmt + chunk(b'data', b'\x18' * 95) + data,
        'replace-format': chunk(b'fmt ', bytes(16)) + data + fmt,
        'extended': extra + chunk(b'fmt ', header + b'abc') + chunk(b'fact', bytes(9)) +
                    data + chunk(b'smpl', sampler + bytes(37)),
        'small-fmt': chunk(b'fmt ', header, 12) + data,
        'small-fact': fmt + chunk(b'fact', words(33), 2) + data,
        'short-format': chunk(b'fmt ', header, 12), 'tiny-fact': fmt + chunk(b'fact', words(33), 2),
        'repeat-sampler': fmt + smpl + chunk(b'smpl', bytes(8)) + data,
        'loop': fmt + data + smpl, 'no-loops': fmt + smpl + data,
        'group': fmt + fact + data + smpl, 'no-pad': fmt + extra[:-1] + data,
        'fail-pad': fmt + data, 'fail-extra': fmt + data + extra,
        'fail-fmt': data + chunk(b'fmt ', header + bytes(4)),
        'fail-fact': data + chunk(b'fact', bytes(6)),
        'fail-smpl': data + chunk(b'smpl', bytes(86)),
        'cut-format': data + fmt[:-2], 'cut-fact': data + fact[:-1], 'cut-smpl': data + smpl[:-3],
        'cut-data': fmt + data[:-3], 'group-short': fmt + data[:-4], 'cut-chunk': fmt + data + b'fmt ',
    }
    body = variants.get(mode, fmt + data)
    riff = b'RIFX' if mode == 'bad-riff' else b'RIFF'
    kind = b'XAVE' if mode == 'bad-wave' else b'WAVE'
    shortfall = {'short-format': 4, 'tiny-fact': 2, 'small-fmt': 4, 'small-fact': 2}
    size = 4 + len(body) - shortfall.get(mode, 0)
    if mode == 'negative-size':
        size = 0xfffffffe
    source = riff + words(size) + kind + body
    return (source[:9] if mode == 'short-riff' else source), payload


class WaveOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, WAVE, 1236, WAVE_SHA, GROUP, 0x45902a, 832, GROUP_SHA)
        self.targets = {k: v for k, v in LOADER.items() if not k.startswith('__')}
        self.targets.update(_Audio_ConvertSampleSign=0x459530, _fseek=SEEK)
        self.bindings = {'_g_fileReadMode': MODE}
        self.services = {**SERVICES, SEEK: ('seek', 3)}
        assert self.image[MODE - BASE:MODE - BASE + 3] == b'rb\0'
        assert self.image[BANKS - BASE:BANKS - BASE + 32] == bytes(32)

    def observe(self, code, mode, bits=8, count=129, start=5, end=77):
        group = mode.startswith('group')
        args = (PAGE, 1, 2) if group else (PAGE, 1, 2, 3)
        e = self.mapped(args, code, group)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(PAGE, b'fixture\0' if group else b'3.WAV\0')
        for addr in (SAMPLE, SECOND):
            e.mem_write(addr, b'\xa5' * 96)
        if not group and mode != 'bank-fail':
            e.mem_write(BANKS + 4, words(BANK))
            e.mem_write(BANK + 8, words(LIST))
            if mode == 'replace':
                e.mem_write(LIST + 12, words(PAGE + 10240))

        source, payload = wave(mode, bits, count, start, end)
        trace, divides, allocated = [], [], []
        position = 0

        def service(uc, address, width, data):
            nonlocal position
            name, n = self.services[address]
            sp = uc.reg_read(UC_X86_REG_ESP)
            params = struct.unpack('<' + 'I' * n, uc.mem_read(sp + 4, n * 4))
            result = 0
            if name == 'read':
                dest, unit, number, stream = params
                assert stream == STREAM
                public = dest in (DATA, SECOND + 96)
                assert public or STACK - 2048 <= dest <= STACK - unit * number
                buf = source[position:position + unit * number]
                trace.append(('fread', dest if public else 'local', unit, number, stream, position, len(buf)))
                if buf:
                    uc.mem_write(dest, buf)
                result = len(buf) // unit if unit else 0
                position += len(buf)
            else:
                trace.append((name, *params))
                if name == 'stream':
                    result = 0 if mode == 'missing' else STREAM
                elif name == 'seek':
                    assert params[0] == STREAM and params[2] == 1
                    if mode.startswith('fail-') and (params[1] != 1 or mode == 'fail-pad'):
                        result = -1
                    else:
                        position += params[1]
                elif name == 'allocate':
                    result = ([SAMPLE, SECOND] if mode == 'twice' else [SAMPLE, BANK, LIST])[len(allocated)]
                    if mode == 'heap-fail' or (mode == 'bank-fail' and allocated):
                        result = 0
                    allocated.append(result)
                elif name == 'fclose':
                    result = -1 if mode == 'bad-close' else 0
                elif name == 'first':
                    uc.mem_write(params[1], bytes(20) + b'3.WAV\0')
                    result = 7
                elif name == 'upper':
                    result = params[0]
                elif name == 'next':
                    result = -1
            uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

        def access(uc, kind, address, width, value, op):
            if PAGE <= address < END or BANKS <= address < BANKS + 32:
                if op == 'read':
                    value = int.from_bytes(uc.mem_read(address, width), 'little')
                trace.append((op, address, width, value & ((1 << (width * 8)) - 1)))

        def divide(uc, vector, data):
            assert vector == 0
            ip = uc.reg_read(UC_X86_REG_EIP)
            if ip == RECIP + 11:
                divides.append('reciprocal')
            else:
                assert WAVE <= ip < WAVE + 1236 if code is None else CANDIDATE <= ip < CANDIDATE + len(code)
                divides.append('width')
            uc.emu_stop()

        for address in self.services:
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        e.hook_add(UC_HOOK_INTR, divide)
        entry = GROUP if group else CANDIDATE if code is not None else WAVE
        if mode in ('width', 'reciprocal'):
            e.emu_start(entry, STOP, count=100000)
            assert divides == [mode]
            faults = []
        else:
            faults = execute(e, entry, args)
        result = None if faults or divides else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            free = [t[1] for t in trace if t[0] == 'free']
            if mode == 'heap-fail':
                assert faults[0][1] == 0
            elif mode == 'width':
                assert read_word(e, SAMPLE + 84) == 44100 and read_word(e, SAMPLE + 80) == 0xa5a5a5a5
            elif mode == 'reciprocal':
                assert read_word(e, SAMPLE + 4) == count
            elif mode in ('normal', 'twice', 'data-first', 'replace', 'replace-format', 'extended', 'loop',
                          'repeat-sampler', 'no-loops', 'small-fmt', 'small-fact', 'group'):
                target = SECOND if mode == 'twice' else SAMPLE
                assert result == 1 and read_word(e, LIST + 12) == target
                if mode == 'twice':
                    assert not free
                width = (bits + 7) & 248
                expected = bytes(v ^ 128 for v in payload) if width == 8 else payload
                if mode not in ('loop', 'repeat-sampler', 'group', 'extended'):
                    start, end = 0, count
                record = e.mem_read(target, 96)
                assert record[:16] == words(target + 96, count, start, (end - start) or (count - start))
                assert record[80:88] == words(width, 44100)
                assert e.mem_read(target + 96, len(payload)) == expected
                reference(record, expected[:count * (1 if width == 8 else 2)], width, count)
            else:
                assert result == 0, mode
                if mode in ('cut-data', 'group-short'):
                    assert [t[0] for t in trace[-2:]] == ['free', 'fclose']
                if mode in ('stereo', 'compressed', 'no-format', 'bank-fail'):
                    assert free == [SAMPLE]
                if mode.startswith('fail-') or mode in ('bad-close', 'cut-chunk', 'cut-format', 'cut-smpl', 'cut-fact'):
                    assert allocated == [SAMPLE] and not free
        return dict(final=dict(faults=faults, divides=divides, result=result, position=position,
                               banks=e.mem_read(BANKS, 32).hex(), arena=digest(e.mem_read(PAGE, END - PAGE))),
                    accesses=trace)

    def compare(self, variants):
        cases = [('normal', bits) for bits in (1, 7, 8, 9, 16, 24, 32, 264)]
        cases += [(mode,) for mode in (
            'data-first', 'twice', 'replace', 'replace-format', 'extended', 'no-loops', 'repeat-sampler',
            'group', 'group-short', 'missing', 'short-riff', 'bad-riff', 'bad-wave', 'negative-size',
            'no-format', 'no-data', 'stereo', 'compressed', 'empty', 'short-format', 'tiny-fact',
            'small-fmt', 'small-fact', 'heap-fail', 'bank-fail', 'bad-close', 'no-pad', 'fail-pad', 'fail-extra', 'fail-fmt',
            'fail-fact', 'fail-smpl', 'cut-format', 'cut-fact', 'cut-smpl', 'cut-data', 'cut-chunk')]
        cases += [('loop', 16, 129, 7, end) for end in (3, 7, 20)]
        cases += [('width', bits) for bits in (0, 249, 256)]
        cases += [('reciprocal', 8, count) for count in (0, 64)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
