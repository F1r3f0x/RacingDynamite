"""Compare LFT slot allocation and ordered glyph publication through Font_Load."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

PARSE, LOAD, INIT, HANDLE = 0x456270, 0x456420, 0x456180, 0x456d40
PARSE_SHA = 'cb425727822dfce52643cd3c6d418c7bb2495aed08be4ae0667f54ad6a67f549'
LOAD_SHA = 'f4c269fd2b0d4fbc491b4f4211b5dd22622c8c20d3d7e3f220eaa94093887441'
TABLE, ERROR, READY, STRINGS = 0x63f2e0, 0x4bab34, 0x4ba6c4, 0x4ba6c8
PAGE, END, FILE, CALLBACK = 0x710000, 0x714000, 0x711000, 0x713000
NEXT, REGISTER, READ, FREE = 0x45b1b0, 0x45b360, 0x4574a0, 0x45b000
SLOT, GLYPHS = 1600, 224


class ParseOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, PARSE, 429, PARSE_SHA, LOAD, 0x45644d, 71, LOAD_SHA)
        assert self.image[READY - BASE:STRINGS + 16 - BASE] == words(0) + b'fontExit()\0\0LFT\0'
        self.targets = dict(_Font_InitSystem=INIT, _Gfx_HandleOpDispatch=HANDLE)
        self.bindings = dict(_g_fontSystemInitialized=READY, _g_fontStrings=STRINGS,
                             _g_fonts=TABLE, _g_fileErrorLine=ERROR)

    def observe(self, code, mode, index=0, ready=1):
        caller = mode.startswith('load')
        slot = TABLE + index * SLOT
        source = {'alias-offset': slot + 18, 'alias-width': slot - 526,
                  'short': END - 1800, 'null': 0, 'last-byte': END - 1}.get(mode, FILE)
        args = (PAGE if caller else source, 17)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(PAGE, b'test.lft\0')
        e.mem_write(READY, words(ready))
        e.mem_write(ERROR, words(123))
        e.mem_write(0x50ebc0, words(CALLBACK))
        e.mem_write(TABLE, b'\xa5' * (30 * SLOT))
        if index != 30:
            e.mem_write(slot, words(0))
        header = bytearray(2124)
        struct.pack_into('<4shHHH', header, 0, b'LFT\0', 100, 0x9abc, 17, 3)
        for i in range(GLYPHS):
            offset = -1
            if mode == 'all' or mode != 'absent' and i in (0, 33, 223):
                offset = i * 16
            if mode == 'offsets' and i < 6:
                offset = (-2, -1, -2124, 0x7fffffff, -0x80000000, 4)[i]
            struct.pack_into('<i', header, 12 + i * 4, offset)
            struct.pack_into('<H', header, 1676 + i * 2, (4 + i) & 0xffff)
        if mode == 'signed':
            struct.pack_into('<h', header, 10, -12)
            struct.pack_into('<h', header, 1676, -32768)
        if mode.startswith('signature') or mode == 'load-bad':
            header[index % 4] ^= 1
        if mode == 'version':
            header[4] = 99
        if mode == 'last-byte':
            header[0] = 0
        if source:
            e.mem_write(source, bytes(header[:END - source]))
        if mode == 'alias-width':
            e.mem_write(slot, words(0))
        trace, calls, descriptors = [], [], []
        ordered = bytearray()

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            ordered.extend(words(op == 'write', address, size, value))
            if address in (ERROR, READY, slot):
                trace.append((op, address, value, len(ordered)))

        def service(uc, address, size, data):
            stack = uc.reg_read(UC_X86_REG_ESP)
            result = 1
            if address == CALLBACK:
                desc, previous = struct.unpack('<2I', uc.mem_read(stack + 4, 8))
                assert not previous
                if descriptors:
                    assert read_word(uc, desc) == 0x10203040
                uc.mem_write(desc, words(0x10203040))
                fields = struct.unpack('<7I', uc.mem_read(desc + 4, 28))
                descriptors.append(fields)
                params = (fields, read_word(uc, slot))
                if mode == 'live' and len(descriptors) == 1:
                    uc.mem_write(source + 10, struct.pack('<h', -13))
                    uc.mem_write(source + 12 + 4, words(0x213))
                    uc.mem_write(source + 1676 + 2, struct.pack('<h', -4))
                    uc.mem_write(source + 12 + 33 * 4, words(-1))
                result = 0 if len(descriptors) == 1 else 0x170000 + len(descriptors)
            elif address == READ:
                params = (read_word(uc, stack + 4),)
                result = 0 if mode == 'load-failed' else source
            elif address == FREE:
                params = struct.unpack('<2I', uc.mem_read(stack + 4, 8))
            elif address == REGISTER:
                params = (read_word(uc, stack + 4),)
            else:
                params, result = (), 37
            calls.append(address)
            trace.append(('service', address, params, result, len(ordered)))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ESP, stack + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, stack))

        for lo, hi in ((TABLE - 600, TABLE + 30 * SLOT - 1), (PAGE, END - 1),
                       (READY, STRINGS + 15), (ERROR, ERROR), (0x50e680, 0x50e680),
                       (0x63c690, 0x63c69b), (0x50ebc0, 0x50ebc0)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=lo, end=hi)
        for address in (READ, FREE, NEXT, REGISTER, CALLBACK):
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        start = LOAD if caller else PARSE if code is None else CANDIDATE
        faults = execute(e, start, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        error = read_word(e, ERROR)
        if code is None:
            if mode in ('short', 'null'):
                assert faults and faults[0][1] == (END if source else 0)
            else:
                assert not faults
                expected = {'load-bad': 1050, 'load-failed': 1000, 'signature': 1050,
                            'version': 1060, 'full': 1030, 'last-byte': 1050}.get(mode)
                assert error == (expected or 123)
                assert result == (0xffffffff if expected else index)
                if not ready and mode != 'load-failed':
                    assert NEXT in calls and calls.index(REGISTER) == calls.index(NEXT) + 1
                if caller and mode != 'load-failed':
                    assert calls[0] == READ and calls[-1] == FREE
                if mode in ('normal', 'load'):
                    assert len(descriptors) == 3
                    assert descriptors[0] == (4, 3, 0, source + 2124, 4, 0, 0)
                    assert e.mem_read(slot + 30, 1) == b'\1' and not read_word(e, slot + 256)
                if mode == 'live':
                    assert descriptors[1][:2] == (0xfffffffc, 0xfffffff3)
                    assert e.mem_read(slot + 1154, 2) == b'\5\0'
                if mode == 'alias-width':
                    assert e.mem_read(slot + 1152, 448) == b'\4\0' * GLYPHS
                if mode == 'alias-offset':
                    assert descriptors[0][3] == source + 2124 + 1
        return dict(final=dict(result=result, faults=faults, error=error, descriptors=descriptors,
                               table=digest(e.mem_read(TABLE - 600, 600 + 30 * SLOT)),
                               state=e.mem_read(READY, 20).hex(), arena=digest(e.mem_read(PAGE, END - PAGE))),
                    accesses=dict(trace=trace, ordered=digest(ordered)))

    def compare(self, variants):
        cases = [(mode, 0, flag) for flag in (0, 1, -1) for mode in
                 ('normal', 'load', 'load-bad', 'load-failed', 'version', 'absent', 'live',
                  'null', 'last-byte', 'short', 'signed', 'offsets')]
        cases += [('normal', slot) for slot in (1, 7, 28, 29)]
        cases += [('signature', i) for i in range(4)]
        cases += [('full', 30), ('all',), ('alias-offset',), ('alias-width',)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
