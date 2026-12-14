"""Named primitive defaults, including the unchecked packet publication."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import (BASE, CANDIDATE, HEAP, MALLOC, PRIMITIVE, PackingOracle,
                                 digest, execute, read_word, row, words)

INIT, TAIL, PAIR_INIT, ALLOC = 0x460b50, 0x45e751, 0x463ab0, 0x45f4a0
NAME, RECORD, PAIR, CONTROL = 0x4bacf8, 0x51aae0, 0x520370, 0x5203b8
END = HEAP + 4096
CALLS = {'_Gfx_InitPairStorageControl': PAIR_INIT, '_Gfx_AllocBytes': ALLOC}
DATA = {'_g_nativeNamedPairStorage': PAIR, '_g_nativeNamedPrimitiveDefault': RECORD,
        '_g_nativeSpriteDefaultName': NAME, '_g_nativeNamedControl': CONTROL}


class NamedInitOracle(PackingOracle):
    def __init__(self, root):
        # The packing fixture authenticates the entire shared primitive caller.
        super().__init__(root)
        self.call = TAIL
        op, displacement = struct.unpack_from('<Bi', self.image, TAIL - BASE)
        assert op == 0xe9 and TAIL + 5 == PRIMITIVE + 326 and TAIL + 5 + displacement == INIT
        assert digest(self.image[INIT - BASE:INIT - BASE + 130]) == (
            '2fc72c837750bc901796befe065be5c30a194bdd09a26ff4c50f9cc21dfcd7d7')
        assert digest(self.image[PAIR_INIT - BASE:PAIR_INIT - BASE + 72]) == (
            '771c561d8b04a3859a6ac714e9ef6660465b32fd1c776a2aefc97f62fe509d61')
        assert self.image[NAME - BASE:NAME - BASE + 8] == b'default\0'
        for address, length in ((RECORD, 77), (PAIR, 16), (CONTROL, 16)):
            assert self.image[address - BASE:address - BASE + length] == bytes(length)

    def observe(self, code, mode, caller):
        e = self.mapped((), code, caller)
        e.mem_map(HEAP, 4096)
        e.mem_write(HEAP, b'\xcc' * 4096)
        poison = b'\x00' if mode == 'zero' else b'\xa5'
        e.mem_write(RECORD, poison * 77)
        e.mem_write(CONTROL, poison * 16)
        e.mem_write(PAIR, poison * 16)
        if mode == 'readonly-record':
            e.mem_protect(RECORD & ~4095, 4096, UC_PROT_READ)
        if mode == 'readonly-control':
            # Protect only after the pair initializer has written this same page.
            assert not caller
        trace, allocations = [], []
        packet = HEAP + 512
        if mode == 'no-packet':
            packet = 0
        elif mode.startswith('short-'):
            packet = END - int(mode.split('-')[1])
        elif mode == 'unaligned':
            packet += 1
        elif mode == 'alias':
            packet = RECORD + 29

        def allocate(uc, address, width, data):
            size = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
            if size == 16:
                reply = packet
                if mode == 'readonly-control':
                    uc.mem_protect(CONTROL & ~4095, 4096, UC_PROT_READ)
            else:
                assert size == 128
                reply = 0 if mode == 'no-pairs' else HEAP + 128 * len(allocations)
            allocations.append((size, reply))
            trace.append(('malloc', size, reply))
            uc.reg_write(UC_X86_REG_EAX, reply)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

        e.mem_write(MALLOC, b'\xc3')
        e.hook_add(UC_HOOK_CODE, allocate, begin=MALLOC, end=MALLOC)
        for address, length in ((RECORD, 77), (PAIR, 16), (CONTROL, 16), (HEAP, 4096)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=address, end=address + length - 1)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=address, end=address + length - 1)
        entry = PRIMITIVE if caller else INIT if code is None else CANDIDATE
        faults = execute(e, entry)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        record = bytes(e.mem_read(RECORD, 77))
        if code is None:
            fault_at = {'no-pairs': 0, 'no-packet': 0, 'readonly-record': RECORD,
                        'readonly-control': CONTROL}.get(mode, END if mode.startswith('short-') else None)
            if fault_at is None:
                assert not faults and result == packet
                assert read_word(e, CONTROL) == 1
                assert e.mem_read(packet, 16) == words(12, 0, 4095, 0)
            else:
                assert len(faults) == 1 and faults[0][1:] == (fault_at, 4)
            if mode in ('no-pairs', 'readonly-record'):
                assert record == poison * 77 and allocations[-1][0] == 128
            else:
                assert [size for size, _ in allocations] == [128] * (1 + caller) + [16]
                pairs = allocations[-2][1]
                assert e.mem_read(PAIR, 16) == words(16, 0, 15, pairs)
                assert e.mem_read(pairs, 128) == bytes(128)
                if mode != 'alias':
                    assert record == (words(NAME, 0) + poison * 4 +
                                      words(0x3f800000, 0x3dcccccd, 0x3f000000, 0x3ecccccd, 0) +
                                      b'\0' + words(packet) + poison * 40)
                if faults:
                    assert e.mem_read(CONTROL, 4) == (bytes(4) if caller else poison * 4)
        return dict(final=dict(faults=faults, result=result, allocations=allocations,
                               record=record.hex(), control=e.mem_read(CONTROL, 16).hex(),
                               pairs=e.mem_read(PAIR, 16).hex(), heap=digest(e.mem_read(HEAP, 4096))),
                    accesses=trace)

    def compare(self, variants):
        modes = ('zero', 'poison', 'no-pairs', 'no-packet', 'unaligned', 'alias',
                 'short-0', 'short-4', 'short-8', 'short-12', 'readonly-record', 'readonly-control')
        return [row(('caller-' if caller else 'direct-') + mode, self.observe(None, mode, caller),
                    {k: self.observe(body, mode, caller) for k, body in variants.items()})
                for caller, choices in ((False, modes), (True, ('poison', 'no-packet', 'short-12')))
                for mode in choices]
