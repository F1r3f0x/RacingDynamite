"""Compare fixed-point renderer slopes in both raster workspaces."""
from itertools import product
import struct

import pefile
from unicorn import UcError, UC_HOOK_INTR, UC_HOOK_MEM_INVALID, UC_MEM_READ_UNMAPPED
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, STACK, CANDIDATE, STOP, OriginalImage, digest, execute, row, words
from windows_tracking import load_target

LEAVES = {
    'Gfx_ComputeTriangleEdgeSlope': (
        0x45d7a0, 'fee5ce3932998c6905816c67a42acfbc80612edfa7abc7d724cc90fec87f3bb2',
        (0x45ca50, 1813, '4458bb7690590a3289e6ce7d99b3a80338382fe2afc3b67a25891b2af0e5f8bf', (0x45cd04, 0x45cd29)),
        (0x45d170, 1569, 'd1d8d33f6f947f949ae7160d07da0fcc3e66d4a67168ad30c5eb80fa62f175f7', (0x45d1fc, 0x45d221))),
    'Gfx_ComputeWorkspaceATriangleSlope': (
        0x45e5d0, '3a5ff8a33d3695a02677653fd016253eea225ac790ae027f3de712cf1f890890',
        (0x45d8a0, 1805, '78d4b4b04194828bc6b6683a6890568822a230369f947edda82cb6222c4640c4', (0x45db4c, 0x45db71)),
        (0x45dfb0, 1561, '739bf60339f6915a8460f79fdaeb474af0426aab014e2b386bd74c2e37ac433e', (0x45e034, 0x45e059))),
}


def signed(value):
    return ((value + 0x80000000) & 0xffffffff) - 0x80000000


class Oracle(OriginalImage):
    targets = {}
    data_targets = {}

    def __init__(self, root, function):
        self.entry, sha, ordinary, clipped = LEAVES[function]
        caller, extent, parent_sha, calls = ordinary
        super().__init__(root, self.entry, 53, sha, caller, calls[0], extent, parent_sha)
        _, raw = load_target(root)
        pe = pefile.PE(data=raw)
        for parent, size, body_hash, offsets in (ordinary, clipped):
            assert digest(pe.get_data(parent-BASE, size)) == body_hash
            for address in offsets:
                op, displacement = struct.unpack_from('<Bi', self.image, address - BASE)
                assert op == 0xe8 and address + 5 + displacement == self.entry
                assert self.image[address + 5 - BASE:address + 8 - BASE] == b'\x83\xc4\x10'

    def capture(self, code, args):
        x0, y0, x1, y1 = args
        e = self.mapped(args, code)
        entry = self.entry if code is None else CANDIDATE
        trace = []
        if y0 == y1:
            expected = 0x80010000 if x1 < x0 else 0x7fff0000
        else:
            numerator = signed((x0 - x1) << 8)
            divisor = signed(y0 - y1)
            magnitude = abs(numerator) // abs(divisor)
            expected = -magnitude if (numerator < 0) != (divisor < 0) else magnitude

        def interrupt(engine, number, _data):
            trace.append(('interrupt', number))
            engine.emu_stop()

        e.hook_add(UC_HOOK_INTR, interrupt)
        if expected == 2**31:
            e.emu_start(entry, STOP, count=1000)
            result = ('divide', tuple(trace)) if trace else e.reg_read(UC_X86_REG_EAX)
            if code is None:
                assert trace == [('interrupt', 0)]
        else:
            faults = execute(e, entry, args)
            assert not faults
            result = e.reg_read(UC_X86_REG_EAX)
            if code is None:
                assert result == (expected & 0xffffffff)
        return dict(final=dict(result=result, returned=e.reg_read(UC_X86_REG_EIP) == STOP), accesses=trace)

    def missing_arg(self, code, present):
        e = self.mapped((), code)
        stack = (STACK & ~4095) + 4096 - (present + 1) * 4
        e.reg_write(UC_X86_REG_ESP, stack)
        e.mem_write(stack, words(STOP, *range(present)))
        faults = []

        def invalid(_engine, kind, address, width, _value, _data):
            faults.append((kind, address, width))
            return False

        e.hook_add(UC_HOOK_MEM_INVALID, invalid)
        try:
            e.emu_start(self.entry if code is None else CANDIDATE, STOP, count=1000)
        except UcError:
            if not faults:
                raise
        if code is None:
            assert faults == [(UC_MEM_READ_UNMAPPED, stack + 16, 4)]
        return dict(final=dict(faults=faults, returned=e.reg_read(UC_X86_REG_EIP) == STOP), accesses=[])

    def compare(self, bodies):
        edges = (-2**31, -0x00800000, -2048, -8, -1, 0, 1, 513, 0x00800000, 2**31 - 1)
        cases = [(x0, 600, x1, 600) for x0, x1 in product(edges, repeat=2)]
        cases += [(x0, y0, x1, y1) for (x0, x1), (y0, y1) in product(
            product(edges, (0, -27, 1, 2**31-1)), ((-1, 0), (0, -1), (173, -123), (-2**31, 2**31-1), (2**31-1,-2**31)))]
        completed = [row(str(args), self.capture(None, args), {name: self.capture(body, args)
                     for name, body in bodies.items()}) for args in cases]
        completed.extend(row(f'{present} readable argument words', self.missing_arg(None, present),
                             {name: self.missing_arg(body, present) for name, body in bodies.items()})
                         for present in range(4))
        return completed
