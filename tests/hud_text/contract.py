"""Exercise direct bitmap text writes, including all five debug coordinate lines."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, STACK, OriginalImage, digest, execute, read_word, row, words

HUD, DEBUG, FORMAT = 0x4133d0, 0x43ec70, 0x4695c0
HUD_SHA = '1c10e666d0fd566d2612b13e9fb2e0b4f6caa6156d1208317df72622df3ace9f'
DEBUG_SHA = '6b02fe48b3805744b7cb7ab24a3869aad9eddc757d9fee0b24639671bc07a53c'
SITES = (0x43ecbe, 0x43ed05, 0x43ed4c, 0x43ed93, 0x43edda)
PAGE, END, FONT, TEXT, DEST, FRAME = 0x710000, 0x716000, 0x711000, 0x713000, 0x714000, 0x563db0
LINES = (b'X 0', b'Y 0', b'Z 0', b'X VIN 0.00', b'Y VIN 0.00')


class HudOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, HUD, 259, HUD_SHA, DEBUG, SITES[0], 374, DEBUG_SHA)
        for site in SITES:
            assert self.image[site - BASE:site - BASE + 5] == b'\xe8' + words(HUD - site - 5)
        assert self.image[0x949bc:0x949c0] == words(0)
        self.bindings = {}

    def observe(self, code, mode, pitch=128, height=2, width=2, gap=1, color=20, text=b'AB', asset=None):
        caller = mode.startswith('debug')
        top, left = 1, 3
        dest, string = DEST, TEXT
        if mode == 'empty':
            text = b''
        if mode == 'negative':
            text = b'\x80\xffA'
        if mode == 'wrapped':
            top, left = 0x40000001, -3
        if mode == 'fault-read':
            text = b'A'
        if mode == 'fault-write':
            dest = END - pitch - left - 1
        if mode == 'later-text':
            dest = TEXT + 1 - pitch - left
            width = height = 1
        if mode == 'pixels':
            dest = FONT + 0x547 - pitch - left
        if mode == 'map':
            dest = FONT + 0xc6 + 66 - pitch - left
        if mode == 'null':
            string = 0
        if mode == 'all-colors':
            text = b'A'
            width, height = 64, 4
        args = () if caller else (left, top, string, dest, pitch, FONT, 0xabcde000 | color)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(DEST, b'\x55' * (END - DEST))
        e.mem_write(TEXT, text + b'\0')
        e.mem_write(FONT + 2, struct.pack('<hhb', height, gap, width))
        e.mem_write(FONT + 0x546, b'\x01\0\x02\xfa' * 128)
        if mode == 'negative':
            for ch, index, advance in ((-128, -1, 3), (-1, -2, 4)):
                e.mem_write(FONT + 0xc6 + ch, struct.pack('<b', index))
                e.mem_write(FONT + 6 + index, struct.pack('<b', advance))
                e.mem_write(FONT + 0x1c6 + 4*index, words(8))
        if mode == 'unmapped':
            e.mem_write(FONT + 0xc6 + 65, b'\xff')
            e.mem_write(FONT + 0x1c2, words(-1))
        if mode == 'all-colors':
            e.mem_write(FONT + 0x546, bytes(range(256)))
        if mode == 'fault-read':
            e.mem_write(FONT + 0x1c6, words(END - FONT - 0x546 - 2))
        if asset is not None:
            e.mem_write(FONT, asset)
        if caller:
            if code is not None:
                for site in SITES[1:]:
                    e.mem_write(site + 1, words(CANDIDATE - site - 5))
            e.mem_write(0x4949bc, words(mode != 'debug-off'))
            e.mem_write(0x525e58, words(FONT))
            e.mem_write(0x553000, words(128))
            e.mem_write(FRAME, b'\x55' * 6400)
            for addr in (0x5532c0, 0x5532b8, 0x553288, 0x6192f8, 0x619318):
                e.mem_write(addr, bytes(8))

        trace, calls, formats = [], [], []

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))

        def call(uc, address, size, data):
            stack = uc.reg_read(UC_X86_REG_ESP)
            if address == FORMAT:
                buffer, fmt, value = struct.unpack('<IId', uc.mem_read(stack + 4, 16))
                pattern = bytes(uc.mem_read(fmt, 16)).split(b'\0')[0]
                line = pattern % value
                formats.append(line.decode())
                uc.mem_write(buffer, line + b'\0')
                uc.reg_write(UC_X86_REG_EAX, len(line))
                uc.reg_write(UC_X86_REG_ESP, stack + 4)
                uc.reg_write(UC_X86_REG_EIP, read_word(uc, stack))
            else:
                calls.append(struct.unpack('<7I', uc.mem_read(stack + 4, 28)))
            trace.append(('call', address == FORMAT, len(formats), len(calls)))

        for lo, hi in ((PAGE, END - 1), (FRAME, FRAME + 6399)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=lo, end=hi)
        entry = HUD if code is None else CANDIDATE
        if caller:
            for address in (FORMAT, entry):
                e.hook_add(UC_HOOK_CODE, call, begin=address, end=address)
        else:
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=STACK + 4, end=STACK + 31)
        # The retail routine advances the third argument in its incoming frame.
        faults = execute(e, DEBUG if caller else entry)
        arguments = None if caller else e.mem_read(STACK + 4, 28).hex()
        if code is None:
            if mode.startswith('fault') or mode == 'null':
                assert faults and faults[0][1] == {'fault-read': END, 'fault-write': END + pitch - 1,
                                                   'null': 0}[mode]
            else:
                assert not faults
                if not caller:
                    assert arguments == words(left, top, string + len(text), *args[3:]).hex()
                if mode == 'debug':
                    assert formats == [line.decode() for line in LINES]
                    assert [c[1] for c in calls] == [0, 10, 20, 30, 40]
                    assert all(c[3:] == (FRAME, 128, FONT, 20) for c in calls)
                if mode == 'all-colors':
                    for y in range(4):
                        expected = bytes((i + color) & 255 if i else 0x55 for i in range(64*y, 64*y+64))
                        assert e.mem_read(dest + (y + 1) * pitch + left, 64) == expected
        return dict(final=dict(arguments=arguments, faults=faults, calls=calls, formats=formats,
                               frame=digest(e.mem_read(FRAME, 6400)),
                               arena=digest(e.mem_read(PAGE, END - PAGE))),
                    accesses=dict(count=len(trace), sha256=digest(repr(trace).encode())))

    def compare(self, variants):
        cases = [(mode,) for mode in ('debug', 'debug-off', 'empty', 'null', 'wrapped', 'pixels',
                                       'map', 'later-text', 'negative', 'fault-read', 'fault-write')]
        cases += [('unmapped', 128, 2, 2, -1)]
        cases += [('all-colors', 128, 4, 64, 1, c) for c in (0, 1, 20, 254, 255)]
        cases += [('size', p, h, w, -1) for p in (0, -128, 7, 128)
                  for h, w in ((0, 1), (1, 0), (2, -1), (2, 1), (3, 4))]
        cases += [('spacing', 128, 2, 3, gap) for gap in (-5, -2, 0, 2, 17)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
