"""Check both half-triangles emitted for the menu spatial index."""
from itertools import permutations
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP, UC_X86_REG_EIP

from table_init.contract import CANDIDATE, STOP, OriginalImage, digest, execute, read_word, row, words

EMIT, REGISTER, DIVIDE = 0x412d70, 0x412d30, 0x412640
EMIT_SHA = '643b2b1b8c4766af412d425265b36fc5e8f51d5044b117aa88a612b60ab2e626'
REGISTER_SHA = 'ed1d41dd7cff0976bd37d2270645e1d823d122c7d0b5af569372fd19b47a29f3'
CURSOR, MESH, OUT, END = 0x4c53ac, 0x710000, 0x711000, 0x712000
OWNER = 0x12345678


class EmitOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, EMIT, 585, EMIT_SHA, REGISTER, 0x412d5d, 55, REGISTER_SHA)
        self.bindings = dict(_g_menuSpatialGridNodesCur=CURSOR)
        self.targets = dict(_Menu_Div16=DIVIDE)

    def observe(self, code, mode, order, zs):
        xs = [2, 7, -2]
        if mode == 'steep':
            xs[1] = 100000
        if mode == 'long-edge':
            xs[2] = -900000
        args = (MESH, 0x7fffffff, 99, -12, OWNER)
        e = self.mapped(args, code)
        e.mem_map(MESH, END - MESH)
        count = dict(empty=0, negative=-3, pair=2, shorten=2).get(mode, 1)
        e.mem_write(MESH, words(3, count))
        for i, (x, z) in enumerate(zip(xs, zs)):
            e.mem_write(MESH + 8 + 12 * i, words(x, -100, z))
        indices = (0, 1, 0x1000) if mode == 'bad-index' else order
        e.mem_write(MESH + 44, words(0, *indices))
        e.mem_write(MESH + 88, words(0, *reversed(order)))
        e.mem_write(OUT, b'\xcc' * 256)
        dest = {'bad-owner': END - 20, 'bad-span': END - 16, 'alias': MESH + 44}.get(mode, OUT)
        e.mem_write(CURSOR, words(dest))
        trace, calls, faults = [], [], []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))
            if mode == 'swap-cursor' and op == 'r' and address == OUT + 8:
                uc.mem_write(CURSOR, words(OUT + 128))
            if mode == 'span-cursor' and op == 'r' and address == MESH + 16 and size == 2:
                uc.mem_write(CURSOR, words(OUT + 128))
            if op == 'w' and address == OUT:
                if mode == 'redirect':
                    uc.mem_write(CURSOR, words(OUT + 128))
                if mode == 'shorten':
                    uc.mem_write(MESH + 4, words(1))
                if mode == 'grow':
                    uc.mem_write(MESH + 4, words(2))

        def divide(uc, pc, size, data):
            # Compare the same edge arguments with a shared signed 16.16
            # arithmetic model. The linked test uses the real Menu_Div16.
            sp = uc.reg_read(UC_X86_REG_ESP)
            dx, dz = struct.unpack('<ii', uc.mem_read(sp + 4, 8))
            calls.append((dx, dz))
            trace.append(('slope', dx, dz))
            result = abs(dx) * 65536 // abs(dz) if dz else None
            if dz and (dx < 0) != (dz < 0):
                result = -result
            if result is None or not -2**31 <= result < 2**31:
                faults.append('divide')
                uc.emu_stop()
                return
            uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        e.hook_add(UC_HOOK_CODE, divide, begin=DIVIDE, end=DIVIDE)
        for start, end in ((CURSOR, CURSOR + 3), (MESH, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=start, end=end)
        entry = EMIT if code is None else CANDIDATE
        if mode in ('steep', 'long-edge'):
            e.emu_start(entry, STOP, count=10000)
            assert faults == ['divide']
        else:
            faults = execute(e, entry, args)
        cursor = read_word(e, CURSOR)
        if code is None:
            if mode.startswith('bad-') or mode in ('steep', 'long-edge'):
                assert len(faults) == 1 and cursor == dest
                if mode == 'long-edge':
                    assert read_word(e, OUT + 8) == 109226 and read_word(e, OUT + 12) == 0xcccccccc
            else:
                assert not faults
                count = 1 if mode == 'shorten' else 2 if mode == 'grow' else count
                halves = (len(set(zs)) - 1) * max(0, count)
                assert cursor == dest + 24 * halves + (128 if mode in ('redirect', 'swap-cursor', 'span-cursor') else 0)
                assert len(calls) == halves * 2
                if mode == 'normal' and zs == (1, 4, 9):
                    assert e.mem_read(OUT, 48) == words(0x80000001, -11, -32768, 109226, 0xb0003, OWNER,
                                                        0x7ffffffd, -3, -32768, -117964, 0xbfffb, OWNER)
        return dict(final=dict(memory=digest(e.mem_read(MESH, END - MESH)), cursor=cursor,
                               calls=calls, faults=faults), accesses=trace)

    def compare(self, variants):
        cases = [('normal', order, zs) for order in permutations(range(3))
                 for zs in ((1, 4, 9), (0, 0, 0), (1, 1, 9), (-9, 2, 2),
                            (-20, 1, 20), (0, 65536, 65537), (-2**31, 0, 2**31 - 1))]
        cases += [(mode, (2, 0, 1), (1, 4, 9)) for mode in
                  ('empty', 'negative', 'pair', 'grow', 'shorten', 'redirect', 'alias', 'swap-cursor', 'span-cursor',
                   'bad-index', 'bad-span', 'bad-owner', 'steep', 'long-edge')]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
