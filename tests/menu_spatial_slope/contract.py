"""Fixed-point slopes used by the spatial triangle emitter."""
import struct

from unicorn import UC_HOOK_INTR, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP

from table_init.contract import BASE, STACK, CANDIDATE, STOP, OriginalImage, execute, row, words

DIVIDE, EMIT = 0x412640, 0x412d70
DIVIDE_SHA = 'dc676d99bd5606962dc1368619090c3aa546f8d46ada4907a30af4b0b6801524'
EMIT_SHA = '643b2b1b8c4766af412d425265b36fc5e8f51d5044b117aa88a612b60ab2e626'


class SlopeOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, DIVIDE, 35, DIVIDE_SHA, EMIT, 0x412e36, 585, EMIT_SHA)
        for call in (0x412e57, 0x412f04, 0x412f25):
            op, offset = struct.unpack_from('<Bi', self.image, call - BASE)
            assert op == 0xe8 and call + 5 + offset == DIVIDE
        self.bindings = {}

    def observe(self, code, dx, dz):
        args = (dx, dz)
        e = self.mapped(args, code)
        entry = DIVIDE if code is None else CANDIDATE
        trace = []

        def write(uc, kind, address, size, value, data):
            trace.append(('write', address, size, value & 0xffffffff))

        def interrupt(uc, number, data):
            trace.append(('interrupt', number))
            uc.emu_stop()

        e.hook_add(UC_HOOK_MEM_WRITE, write, begin=STACK, end=STACK + 8)
        quotient = (abs(dx) * 65536 // abs(dz)) if dz else None
        if dz and (dx < 0) != (dz < 0):
            quotient = -quotient
        if quotient is None or not -2**31 <= quotient < 2**31:
            e.hook_add(UC_HOOK_INTR, interrupt)
            e.emu_start(entry, STOP, count=2000)
            if code is None:
                assert trace == [('interrupt', 0)]
            result = ('fault', trace) if e.reg_read(UC_X86_REG_EIP) != STOP else ('unexpected-return',)
        else:
            assert not execute(e, entry, args)
            result = e.reg_read(UC_X86_REG_EAX)
            if code is None:
                assert result == quotient & 0xffffffff and not trace
        assert e.mem_read(STACK + 4, 8) == words(*args)
        return dict(final=dict(result=result), accesses=trace)

    def compare(self, variants):
        cases = [(dx, dz) for dx in (-2**31, -2147450881, -65537, -32768, -9, -1, 0, 1, 5,
                                     32767, 32768, 32769, 65537, 2147450881, 2**31 - 1)
                 for dz in (-2**31, -65536, -65535, -3, -1, 0, 1, 3, 5, 65535, 65536, 2**31 - 1)]
        return [row(f'{dx}/{dz}', self.observe(None, dx, dz),
                    {k: self.observe(body, dx, dz) for k, body in variants.items()}) for dx, dz in cases]
