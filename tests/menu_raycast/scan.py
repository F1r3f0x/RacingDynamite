"""Private spatial scan ABI and its conversion at the sole game caller."""
import struct

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX,
                               UC_X86_REG_EDX, UC_X86_REG_EDI, UC_X86_REG_ESI)

from table_init.contract import CANDIDATE, OriginalImage, digest, execute, row, words

RAY, POS, NEG = 0x412fc0, 0x446578, 0x4465e1
RAY_SHA = 'b1549103198ca4392a05ee3dca7a3040e4e2d60c96da1836197dc87198f1fa1d'
POS_SHA = 'de550388c60cf760c4660c6b48b62a06fb55fabbdc5642ec15b9ab2484644589'
NEG_SHA = 'e2aa05d2f87f7e3dd323102efef3dc1b425681ccef95a6bf6ec33ac569317cac'
TABLE, ROW, OBJECT, OUT, END = 0x710000, 0x710100, 0x710200, 0x710300, 0x711000


class ScanOracle(OriginalImage):
    def __init__(self, root, positive):
        self.positive = positive
        self.entry = POS if positive else NEG
        super().__init__(root, self.entry, 105, POS_SHA if positive else NEG_SHA,
                         RAY, 0x413030 if positive else 0x41304f, 958, RAY_SHA)
        self.bindings = {}

    def observe(self, code, mode, x=0, z=0, left=0, right=0):
        sign = 1 if self.positive else -1
        z *= sign
        count = {'empty': 0, 'pair': 2, 'table': 2, 'future': 2, 'huge': 0xffffffff}.get(mode, 1)
        table = END if not count else END - 4 if mode in ('lookahead', 'huge') else TABLE
        obj = END if mode == 'bad-object' else OBJECT
        dest = {'offset': ROW + 18, 'table': TABLE + 4, 'future': ROW + 24,
                'mesh': OBJECT + 4, 'partial': END - 4, 'bad-output': END}.get(mode, OUT)
        args = (table, count, x, z, dest)
        # Seed the original private interface at the same stack depth as a
        # normal call, then normalize only the live output cursor.
        e = self.mapped(args, code)
        e.mem_map(TABLE, END - TABLE)
        e.mem_write(TABLE, b'\xcc' * 4096)
        if count:
            e.mem_write(table, words(ROW, ROW + 24, END)[:END - table])
        e.mem_write(ROW, words(0, 0, left, right, 0x81230000 | (sign * 7 & 65535), obj))
        e.mem_write(ROW + 24, words(0, 0, left, right, 0x000f0000 | (sign * 7 & 65535), obj))
        e.mem_write(OBJECT, words(0, 0xfffffffc, 0, 0, 0, 0))
        trace = []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))
            if mode == 'reload' and op == 'w' and address == OUT:
                uc.mem_write(ROW + 20, words(OBJECT + 4))
                uc.mem_write(OBJECT + 8, words(0x45678))

        e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=TABLE, end=END - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=TABLE, end=END - 1)
        if code is None:
            # The caller restores its saved registers. Only EBP is preserved
            # by these kernels. Check the private return and stack separately.
            from unicorn import UcError, UC_HOOK_MEM_INVALID
            from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EBP
            from table_init.contract import STOP, STACK
            for reg, value in zip((UC_X86_REG_ESI, UC_X86_REG_ECX, UC_X86_REG_EDX,
                                   UC_X86_REG_EBX, UC_X86_REG_EDI), args):
                e.reg_write(reg, value & 0xffffffff)
            bp = e.reg_read(UC_X86_REG_EBP)
            faults = []

            def fault(uc, kind, address, size, value, data):
                faults.append((kind, address, size))
                return False

            e.hook_add(UC_HOOK_MEM_INVALID, fault)
            try:
                e.emu_start(self.entry, STOP, count=20000)
            except UcError:
                if not faults:
                    raise
            if not faults:
                assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK + 4
                assert e.reg_read(UC_X86_REG_EBP) == bp
                assert e.mem_read(STACK, 24) == words(STOP, *args)
            assert bool(faults) == (mode in ('lookahead', 'huge', 'bad-object', 'partial', 'bad-output'))
            if mode == 'pair':
                assert e.mem_read(dest, 16) == words(OBJECT, 0x20488, OBJECT, 56)
            if mode == 'lookahead':
                assert e.mem_read(dest, 8) == words(OBJECT, 0x20488)
            if mode == 'bad-object':
                assert e.mem_read(dest, 4) == words(END)
        else:
            faults = execute(e, CANDIDATE)
        cursor = None if faults else e.reg_read(UC_X86_REG_EDI if code is None else UC_X86_REG_EAX)
        return dict(final=dict(memory=digest(e.mem_read(TABLE, END - TABLE)), cursor=cursor, faults=faults),
                    accesses=trace)

    def compare(self, variants):
        cases = [('edge', x, z, left, right) for x in (-7, 0, 7) for z in (-1, 0, 1, 7, 8)
                 for left, right in ((0, 0), (-65536, 65536), (65536, -65536), (0x7fffffff, -2147483647))]
        cases += [(mode,) for mode in ('empty', 'pair', 'table', 'future', 'mesh', 'offset', 'reload',
                                       'lookahead', 'huge', 'bad-object', 'partial', 'bad-output')]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
