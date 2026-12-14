"""Check li02 and li03 expansion and live destination pointers in the menu loader."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import CANDIDATE, OriginalImage, digest, execute, read_word, row, words

LOADER, ALLOC, CREATE, POOL = 0x40ffe0, 0x45ae10, 0x45ad80, 0x63a300
LOADER_SHA = '169f095b3352d6d7e613103b20071b372ad2d53cf81b84edb6f5d2434c6afe57'
PARSERS = {
    'li02': (0x410230, 242, 'c99dc700968b50692382a37b7863374d81b7943f2670810bae40a9fd4d9c7929', 0x41008b),
    'li03': (0x410330, 270, '67e235f87849ca5a8ac131c0af914e49a19654faed44214ded68d6dadf892af6', 0x41009c),
}
BASE, A, B, OUTPUT, OTHER, BAD = 0x710000, 0x710400, 0x710600, 0x710800, 0x710a00, 0x720000


class ModelOracle(OriginalImage):
    def __init__(self, root, kind):
        self.entry, size, sha, call = PARSERS[kind]
        super().__init__(root, self.entry, size, sha, LOADER, call, 397, LOADER_SHA)
        self.pair = kind == 'li03'
        self.tag = kind.encode()
        self.cell = 0x4c4c58 if self.pair else 0x4c4c64
        self.stride = 32 if self.pair else 28
        self.bindings = {'_g_menuMemoryPool': POOL, '_g_menuModelChunkLi0' + kind[-1] + 'Table': self.cell}
        self.targets = {'_Mem_Alloc': ALLOC}

    def observe(self, code, mode, size, index):
        caller = mode.startswith('loader')
        chunk = BASE + 1 if mode == 'odd' else BASE
        args = (chunk, A, B) if self.pair or caller else (chunk, A)
        e = self.mapped(args, code, caller)
        e.mem_map(BASE, 4096)
        e.mem_write(BASE, b'\xa5' * 4096)
        e.mem_write(POOL, words(17))
        e.mem_write(self.cell, words(0xdeadbeef))
        data = struct.pack('<6H', 0x8000, 0xffff, 0x8001, 4, 0xabcd, 6)
        data += words(index if not self.pair else (index & 0xffff) | (1 << 16))
        # The loader rejects an unknown following tag even after a successful child.
        e.mem_write(chunk, self.tag + words(size) + data * 3 + b'bad!')
        e.mem_write(A, words(*range(0x1010, 0x1050)))
        e.mem_write(B, words(0x1abc, 0xdef0, 0))
        if mode == 'high':
            e.mem_map(BASE + 0x40000, 4096)
            for addr in (A, B):
                e.mem_write(addr + 65535 * 4, words(0xcafe + addr))
            e.mem_write(chunk + 20, words(-1))
        if mode == 'bad-b':
            e.mem_write(chunk + 22, b'\xff\xff')
        result_ptr = {'fail': 0, 'loader-fail': 0, 'in-place': chunk + 8,
                      'lookup': A, 'dest-fault': BASE + 4096 - 16}.get(mode, OUTPUT)
        trace, allocations = [], []
        redirected = False

        def service(uc, pc, width, unused):
            sp = uc.reg_read(UC_X86_REG_ESP)
            if pc == CREATE:
                trace.append(('pool', read_word(uc, sp + 4)))
                value = 23
            else:
                request = struct.unpack('<II', uc.mem_read(sp + 4, 8))
                allocations.append(request)
                trace.append(('alloc', *request))
                value = result_ptr
                if mode == 'replace':
                    uc.mem_write(chunk + 8, b'\x77\x77')
                    uc.mem_write(chunk + 4, words(0))
            uc.reg_write(UC_X86_REG_EAX, value)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, width, value, op):
            nonlocal redirected
            if op == 'read':
                if address == self.cell and redirected:
                    uc.mem_write(self.cell, words(OTHER if mode == 'redirect' else BAD))
                    redirected = False
                value = int.from_bytes(uc.mem_read(address, width), 'little')
            elif address == OUTPUT + 4 and mode in ('redirect', 'bad-reload'):
                redirected = True
            trace.append((op, address, width, value & 0xffffffff))

        for pc in (ALLOC, CREATE):
            e.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
        for start, end in ((BASE, BASE + 0x40fff), (POOL, POOL + 3), (0x4c4c50, 0x4c4caf)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)
        faults = execute(e, LOADER if caller else self.entry if code is None else CANDIDATE, args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert allocations == [(23 if caller else 17, (int(size / 16) * self.stride) & 0xffffffff)]
            assert read_word(e, self.cell) == (OTHER if mode == 'redirect' else BAD if mode == 'bad-reload' else result_ptr)
            if self.pair and mode == 'in-place':
                # Earlier coordinate stores replace the first lookup index.
                assert len(faults) == 1 and faults[0][1:] == (A + 0xff00 * 4, 4)
            elif mode in ('dest-fault', 'bad-reload', 'bad-a', 'bad-b'):
                assert len(faults) == 1
            else:
                assert not faults
                assert result == (0xffffffff if caller or not result_ptr else 0)
            if mode == 'direct' and size >= 16:
                if self.pair:
                    expected = words(0xff800000, 0xffffff00, 0x800100, 1024, 0xabcd00, 1536, 0x1010 + index, 0xdef0)
                else:
                    expected = words(0x8000, 0xffff, 0x8001, 4, 0xabcd, 6, 0x1010 + (index if 0 <= index <= 30 else 0))
                assert e.mem_read(OUTPUT, len(expected)) == expected
        return dict(final=dict(result=result, faults=faults, allocations=allocations,
                               tables=digest(e.mem_read(0x4c4c50, 96)), heap=digest(e.mem_read(BASE, 4096))),
                    accesses=trace)

    def compare(self, variants):
        cases = [('direct', size, 30) for size in (-2147483648, -33, -16, -15, -1, 0, 1, 15, 16, 17, 31, 32, 48)]
        indices = (0, 1, 29, 30, 31, 32, 63) if self.pair else (-2147483648, -1, 0, 1, 29, 30, 31, 2147483647)
        cases += [('direct', 33, index) for index in indices]
        cases += [('fail', size, 0) for size in (-17, 0, 16, 2147483647)]
        cases += [(mode, 48, 30) for mode in ('loader', 'loader-fail', 'odd', 'in-place', 'redirect',
                                              'bad-reload', 'dest-fault', 'replace', 'lookup', 'high')]
        if self.pair:
            cases += [('bad-a', 16, 65535), ('bad-b', 16, 0)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
