"""Check all 768 palette components and their live access order."""
import hashlib
import struct

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, row


BLEND, TICK = 0x4464f0, 0x402c00
SOURCE, TARGET, DEST, END = 0x710000, 0x710400, 0x710800, 0x711000


class BlendOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, BLEND, 109,
                         'f5ca362924bdd66f8c9803bd4313dc4b8ae1f47e69f7a2e73ff42b369ca3d200',
                         TICK, 0x40348e, 3307,
                         'c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e')
        for site in (0x4034de, 0x403533):
            op, rel = struct.unpack_from('<Bi', self.image, site - BASE)
            assert op == 0xe8 and site + 5 + rel == BLEND

    def observe(self, code, mode, factor):
        source = {'short-source': END - 17, 'unused': END}.get(mode, SOURCE)
        target = END - 27 if mode == 'short-target' else TARGET
        dest = {'short-output': END - 93, 'source': SOURCE + 1, 'target': TARGET + 1,
                'back': TARGET - 1, 'in-place': SOURCE}.get(mode, DEST)
        args = source, target, dest, factor
        e = self.mapped(args, code)
        e.mem_map(SOURCE, END - SOURCE)
        data = bytes((i * 73 + i // 3 + 51) & 255 for i in range(END - SOURCE))
        e.mem_write(SOURCE, data)
        trace = hashlib.sha256()
        prefix = []
        events = 0
        reads = 0

        def access(uc, kind, address, size, value, write):
            nonlocal events, reads
            assert size == 1
            if not write:
                value = uc.mem_read(address, 1)[0]
                if mode == 'reload' and address == SOURCE:
                    reads += 1
                    if reads == 2:
                        uc.mem_write(address, b'\x77')
                        value = 119
            trace.update(struct.pack('<BIB', write, address, value))
            events += 1
            if events <= 8:
                prefix.append((write, address, value))

        e.hook_add(UC_HOOK_MEM_READ, access, 0, begin=SOURCE, end=END - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 1, begin=SOURCE, end=END - 1)
        faults = execute(e, BLEND if code is None else CANDIDATE, args)
        if code is None:
            assert bool(faults) == (mode in ('short-output', 'short-target') or
                                    (mode in ('unused', 'short-source') and factor < 256))
            if mode == 'reload':
                assert reads == (2 if factor < 256 else 0)
            if mode == 'normal':
                assert events == 768 * (4 if factor < 256 else 2)
                for i in range(768):
                    a, b = data[i], data[i + 1024]
                    product = ((b - a) * factor + 2**31) % 2**32 - 2**31
                    change = abs(product) // 256
                    expected = a + (-change if product < 0 else change) if factor < 256 else b
                    assert e.mem_read(DEST + i, 1)[0] == expected & 255
        return dict(final=dict(faults=faults, memory=digest(e.mem_read(SOURCE, END - SOURCE))),
                    accesses=prefix + [('sequence', events, trace.hexdigest())])

    def compare(self, variants):
        cases = [('normal', factor) for factor in
                 (-2**31, -1879048193, -256, -1, 0, 1, 127, 128, 255, 256, 257, 2**31 - 1)]
        cases += [(mode, f) for mode in ('short-output', 'short-target', 'short-source', 'unused',
                                        'source', 'target', 'back', 'in-place', 'reload')
                  for f in (-777, 0, 128, 256)]
        return [row(f'{mode}-{factor}', self.observe(None, mode, factor),
                    {k: self.observe(code, mode, factor) for k, code in variants.items()})
                for mode, factor in cases]
