"""Ordered byte operations of the Windows lightmap RGB helpers."""
import hashlib
import struct

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE

from table_init.contract import STACK, CANDIDATE, OriginalImage, digest, execute, row, words

BAKE = 0x463cd0
BAKE_SHA = '0d5b17fe02d31906e961826f3cc6bfb5c415a645255fefb95edbc975aef9da87'
HELPERS = {
    'clear': (0x464ff0, 62, 'ddcd486ce8b3829f1ee5cc0482c8a202ffe0c1022989631cf76001f7226f1801', 0x464643),
    'expand': (0x465030, 121, '16ae39c9e8d182cfe472a73a85665680ce123aff1997d91bb3e6e6c02f1d8bcd', 0x464734),
    'quantize': (0x464b80, 122, '19f3cb8e0d6e8a6762c6c9fa8de35d30bea5cac0352377cada610e80181e1b49', 0x4647fb),
}
BASE, SOURCE, DEST, LUT, END = 0x6f0000, 0x6f1000, 0x70c000, 0x71c000, 0x730000


class PixelOracle(OriginalImage):
    def __init__(self, root, kind):
        self.entry, size, sha, call = HELPERS[kind]
        super().__init__(root, self.entry, size, sha, BAKE, call, 3760, BAKE_SHA)
        self.kind = kind
        self.bindings = {}
        self.palette = bytes((i * 59 + (i >> 8) * 137 + 13) & 255 for i in range(32768))

    def observe(self, code, mode, width, height, stride):
        src, dst, lut = SOURCE, DEST, LUT
        clear, quantize = self.kind == 'clear', self.kind == 'quantize'
        pixels = bytes((i * 91 + 135) % 256 for i in range(1024))
        if mode == 'cube':
            pixels = bytes(8 * ((i >> shift) & 31) + (i & 7)
                           for i in range(32768) for shift in (10, 5, 0))
        if mode == 'forward':
            dst = src + 2
        if mode == 'behind':
            dst = src - 1
        if mode == 'alias-table':
            dst = lut + 1
            pixels = bytes(128)
        if mode == 'bad-table':
            lut = END
        if mode == 'bad-read':
            src = END - 1
        if mode == 'bad-write':
            dst = END - 4
        if mode == 'wrap':
            src = dst = 0xfffffffc
        dst_stride = -stride if mode == 'opposite' else stride
        args = (dst, width, height, dst_stride) if clear else (src, width, height, stride, dst, dst_stride, lut)
        e = self.mapped(args, code)
        e.mem_map(BASE, END - BASE)
        e.mem_write(SOURCE, pixels)
        e.mem_write(DEST - 512, b'\xcc' * 33792)
        e.mem_write(LUT, self.palette)
        trace, order = [], hashlib.sha256()

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            event = (op, address, size, value & 0xffffffff)
            if mode == 'cube':
                order.update(struct.pack('<BIBI', op == 'w', *event[1:]))
            else:
                trace.append(event)

        e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=BASE, end=END - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=BASE, end=END - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=STACK + 4, end=STACK + len(args) * 4)
        # The quantizer changes its incoming source and destination slots.
        # Check these separately from the standard return and register checks.
        faults = execute(e, self.entry if code is None else CANDIDATE)
        incoming = bytes(e.mem_read(STACK + 4, len(args) * 4))
        if code is None:
            if mode.startswith('bad'):
                assert len(faults) == 1
            else:
                assert not faults
                expected_args = list(args)
                if quantize:
                    expected_args[0] += max(0, height) * stride
                    expected_args[4] += max(0, height) * dst_stride
                assert incoming == words(*expected_args)
            if mode == 'cube':
                assert e.mem_read(dst, width) == self.palette
            if mode == 'row':
                if clear:
                    expected = bytes([12]) * (3 * width)
                elif quantize:
                    expected = bytes(self.palette[(r >> 3) * 1024 + (g >> 3) * 32 + (b >> 3)]
                                     for r, g, b in struct.iter_unpack('3B', pixels[:width * 3]))
                else:
                    expected = b''.join(self.palette[3 * v:3 * v + 3] for v in pixels[:width])
                assert e.mem_read(dst, len(expected)) == expected
        if mode == 'cube':
            trace.append(('ordered-access-sha256', order.hexdigest()))
        return dict(final=dict(args=incoming.hex(), faults=faults, memory=digest(e.mem_read(BASE, END - BASE))),
                    accesses=trace)

    def compare(self, variants):
        cases = [('rows', w, h, stride) for w in (-2, 0, 1, 5) for h in (-1, 0, 1, 3)
                 for stride in (-23, 0, 2, 23)]
        cases += [('bad-write', 8, 2, 25), ('row', 256, 1, 768), ('wrap', 0, 2, 16)]
        if self.kind != 'clear':
            cases += [(mode, 8, 3, 25) for mode in ('forward', 'behind', 'alias-table', 'opposite',
                                                    'bad-table', 'bad-read')]
        if self.kind == 'quantize':
            cases.append(('cube', 32768, 1, 98304))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
