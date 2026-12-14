"""Compare live source, destination and lookup reads in the race shade blit."""
import hashlib
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

BLIT, PROGRESS, CALL2 = 0x446240, 0x418a60, 0x418b4d
BLIT_SHA = '31f851623a11042caed9db4f36afbb33985b07c29aaf774956a67b562fe8e7eb'
PROGRESS_SHA = 'ecb865ea4f079dfbb57944e1e638751303f16a083b5e2b5b1a67af1dae8ab239'
PAGE, END, SHADES, DEST, BACK = 0x700000, 0x730000, 0x710000, 0x720200, 0x724000
SRC, FRAME, COPY = PAGE + 512, 0x563db0, 0x731000
TABLE = bytes((3 * (i >> 8) + i) & 255 for i in range(65536))
SOURCE = bytes((13 * i + 5) & 255 for i in range(320 * 125))
BACKGROUND = bytes((23 * i) & 255 for i in range(320 * 27 + 0x34e))


class ShadeOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, BLIT, 136, BLIT_SHA, PROGRESS, 0x418b0e, 257, PROGRESS_SHA)
        assert self.image[CALL2 - BASE:CALL2 - BASE + 5] == b'\xe8' + words(BLIT - CALL2 - 5)
        assert self.image[0x79818:0x79820] == bytes.fromhex('734694f6065f883f')
        self.bindings = {}

    def observe(self, code, mode, left=1, top=2, right=6, bottom=5, pitch=11, step=13):
        caller = mode == 'loading'
        src, dest, table = SRC, DEST, SHADES
        if mode == 'all-pairs':
            src, dest = PAGE, DEST - 512
        elif mode == 'overlap':
            dest = SRC + pitch * top + left - 2 * step - 2
        elif mode == 'reverse':
            dest = SRC + pitch * top + left - 2 * step - 4
        elif mode == 'table':
            dest = SHADES + 0x100
        elif mode == 'source-end':
            src = END - 2 - top * pitch - left
        elif mode == 'dest-end':
            dest = END - 2 - 2 * step - 3
        elif mode == 'null':
            src = dest = table = 0
        elif mode == 'lookup-end':
            table = END - 256
        args = (50,) if caller else (src, left, top, right, bottom, dest, 3, 2, table, pitch, step)
        if mode == 'all-pairs':
            args = (src, 0, 0, 256, 256, dest, 0, 0, table, 256, 256)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(SRC, SOURCE)
        e.mem_write(DEST, bytes(range(256)) * 4)
        e.mem_write(SHADES, TABLE)
        e.mem_write(BACK, BACKGROUND)
        e.mem_write(FRAME, b'\x53' * 64000)
        if mode == 'all-pairs':
            e.mem_write(src, b''.join(bytes([n]) * 256 for n in range(256)))
            e.mem_write(dest, bytes(range(256)) * 256)
        if mode == 'table':
            # Each pixel selects the previous destination cell as its lookup byte.
            e.mem_write(SRC + top * pitch + left, bytes([1]) * 5)
            e.mem_write(dest + 2 * step + 3, bytes([0, 29, 30, 31, 32]))
        if mode == 'extremes':
            e.mem_write(SRC + top * pitch + left, b'\0\xff')
            e.mem_write(dest + 2 * step + 3, b'\0\xff')
        if caller:
            if code is not None:
                e.mem_write(CALL2 + 1, words(CANDIDATE - CALL2 - 5))
            e.mem_map(COPY, 4096)
            for addr, value in ((0x525e94, BACK), (0x563d40, SRC), (0x5dfe64, SHADES),
                                (0x553000, 320), (0x563c10, 200), (0x4949c4, 1), (0x50eb80, COPY),
                                (0x552fd4, 0), (0x639933, 0), (0x63f2e0, 1), (0x63f2e8, 1)):
                e.mem_write(addr, words(value))

        trace, calls = [], []
        ordered = hashlib.sha256()
        reads = writes = 0

        def access(uc, kind, address, size, value, op):
            nonlocal reads, writes
            if not (PAGE <= address < END or FRAME <= address < FRAME + 64000):
                return
            if op == 'read':
                reads += 1
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            else:
                writes += 1
            value &= (1 << (size * 8)) - 1
            ordered.update(struct.pack('<BIII', op == 'write', address, size, value))
            if not caller and mode != 'all-pairs':
                trace.append((op, address, size, value))

        def call(uc, address, size, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            if address == COPY:
                calls.append(('copy', *struct.unpack('<9I', uc.mem_read(sp + 4, 36)),
                              digest(uc.mem_read(FRAME, 64000))))
                uc.reg_write(UC_X86_REG_EAX, 1)
                uc.reg_write(UC_X86_REG_ESP, sp + 4)
                uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            else:
                calls.append(('blit', *struct.unpack('<11I', uc.mem_read(sp + 4, 44))))

        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        entry = CANDIDATE if code is not None else BLIT
        if caller:
            for addr in (entry, COPY):
                e.hook_add(UC_HOOK_CODE, call, begin=addr, end=addr)
        faults = execute(e, PROGRESS if caller else entry, args)
        if code is None:
            if caller:
                assert not faults and calls[:2] == [
                    ('blit', SRC, 0, 50, 119, 75, FRAME, 0, 4, SHADES, 320, 320),
                    ('blit', SRC, 119, 100, 320, 125, FRAME, 119, 4, SHADES, 320, 320)]
                assert len(calls) == 3 and calls[2][:-1] == ('copy', FRAME, 320, 0, 0, 320, 200, 0x50e778, 0, 0)
                assert reads == 27 * 191 + 3 * 8000 and writes == 27 * 191 + 8000
            elif mode == 'all-pairs':
                assert not faults and reads == 3 * 65536 and writes == 65536
                assert e.mem_read(dest, 65536) == TABLE
            elif mode.endswith('-end'):
                assert len(faults) == 1
                if mode != 'lookup-end':
                    assert writes == 2 and faults[0][1] == END
            else:
                assert not faults
                assert writes == max(right - left, 0) * max(bottom - top, 0)
                assert reads == 3 * writes
                for i in range(0, len(trace), 4):
                    a, b, c, out = trace[i:i + 4]
                    assert c[1] == table + a[3] * 256 + b[3]
                    assert out == ('write', b[1], 1, c[3])
        trace.append(('ordered', reads, writes, ordered.hexdigest()))
        return dict(final=dict(faults=faults, arena=digest(e.mem_read(PAGE, END - PAGE)),
                               screen=digest(e.mem_read(FRAME, 64000)), calls=calls), accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('loading', 'all-pairs', 'normal', 'overlap', 'reverse', 'table', 'extremes',
                                       'source-end', 'dest-end', 'lookup-end')]
        cases += [('null', 0, 0, w, h) for w, h in ((0, 3), (5, 0), (-1, 2), (4, -1))]
        cases += [('stride', -2, -1, 4, 3, pitch, step)
                  for pitch in (-9, 0, 3, 13) for step in (-11, 0, 4, 17)]
        cases += [('single', 0, 0, 1, 1), ('wrapped', 0, 2, 3, 3, 0x80000000, 0x80000000)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
