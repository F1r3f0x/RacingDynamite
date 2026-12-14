"""Replay the square-table and sprite packing initialization effects."""

import hashlib
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_EDI,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP)

from windows_tracking import load_target

BASE, STACK, STOP, CANDIDATE = 0x400000, 0x900800, 0x920000, 0x740000
HEAP, MALLOC = 0x730000, 0x469400
PRESERVED = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
VALUES = (0x11223344, 0x55667788, 0x99aabbcc, 0xddeeff00)
SQUARES, SHADING, SHADE_CALL = 0x402260, 0x402320, 0x402327
TABLE, CENTER, POINTER = 0x63a820, 0x63acd0, 0x47c67c
ALTERNATE, UNMAPPED = 0x710800, 0x720000
PACKING, PRIMITIVE, PACKING_CALL = 0x4614d0, 0x45e610, 0x45e73d
TEMPLATE, BUCKETS, HEAD = 0x51fc00, 0x51ff58, 0x51fe40
BUCKET_BYTES, BUCKET_GUARD = 257 * 4, 0x520000
SQUARE_DATA = {'_g_tableOfSquares': POINTER, '_s_tableOfSquaresStorage': TABLE}
PACKING_DATA = {'_g_spritePackingTemplate': TEMPLATE,
                '_g_spritePackingBuckets': BUCKETS, '_g_spritePackingPages': HEAD}


def digest(value):
    return hashlib.sha256(value).hexdigest()


def words(*values):
    return struct.pack('<' + 'I' * len(values), *(v & 0xffffffff for v in values))


def read_word(engine, address):
    return struct.unpack('<I', engine.mem_read(address, 4))[0]


def row(label, original, variants):
    comparisons = {name: dict(final_equal=outcome['final'] == original['final'],
                              ordered_writes_equal=outcome['accesses'] == original['accesses'], **outcome)
                   for name, outcome in variants.items()}
    return dict(case=label, original=original, comparisons=comparisons)


class OriginalImage:
    def __init__(self, root, entry, extent, body_hash, caller, call, caller_extent, caller_hash):
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(entry - BASE, extent)) == body_hash
        assert digest(pe.get_data(caller - BASE, caller_extent)) == caller_hash
        opcode, displacement = struct.unpack('<Bi', pe.get_data(call - BASE, 5))
        assert opcode == 0xe8 and call + 5 + displacement == entry
        self.call = call

    def mapped(self, args, code, caller=False):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.size)
        e.mem_write(BASE, self.image)
        e.mem_map(STACK & ~4095, 4096)
        e.mem_write(STACK, words(STOP, *args))
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        if code is not None:
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, code)
            if caller:
                e.mem_write(self.call + 1, words(CANDIDATE - self.call - 5))
        return e


def execute(e, entry, args=()):
    faults = []

    def fault(_, code, address, width, value, data):
        faults.append((code, address, width))
        return False

    e.hook_add(UC_HOOK_MEM_INVALID, fault)
    try:
        e.emu_start(entry, STOP, count=2000000)
    except UcError:
        if not faults:
            raise
    if not faults:
        assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert e.mem_read(STACK, 4 * (1 + len(args))) == words(STOP, *args)
        assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES
        assert e.reg_read(UC_X86_REG_EFLAGS) & 0x400 == 0
    return faults


class SquareOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, SQUARES, 67, '1e969149395c43987ead4e6aeab054889c05a3358b960ba6b09433a085353e9e',
                         SHADING, SHADE_CALL, 142, '03ed03dd8b17052cf4dffaee05ecd4b2fc7b3b5dac6dc15340a396e6cff0215a')

    def square(self, code, mode):
        e = self.mapped((), code)
        e.mem_map(ALTERNATE & ~4095, 4096)
        e.mem_write(ALTERNATE & ~4095, b'\x3b' * 4096)
        e.mem_write(TABLE, b'\xa5' * (601 * 4))
        e.mem_write(POINTER, words(CENTER if mode == 'already-current' else 0))
        mutations = {'interfere-with-square': (CENTER + 17 * 4, 0x12345678),
                     'redirect': (POINTER, ALTERNATE), 'redirect-unmapped': (POINTER, UNMAPPED)}
        trace, pending = [], False

        def access(engine, kind, address, size, value, op):
            nonlocal pending
            if not (address == POINTER or TABLE <= address < TABLE + 601 * 4
                    or ALTERNATE - 1200 <= address < ALTERNATE + 1204):
                return
            if op == 'read' and address == POINTER and pending:
                destination, replacement = mutations[mode]
                engine.mem_write(destination, words(replacement))
                pending = False
            trace.append((op, address, size, value & 0xffffffff if op == 'write' else None))
            if op == 'write' and address == CENTER + 17 * 4 and mode in mutations:
                # Wait for the observed store to complete before changing state for the reload.
                pending = True

        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        faults = execute(e, CANDIDATE if code is not None else SQUARES)
        assert not pending
        assert read_word(e, TABLE) == read_word(e, TABLE + 600 * 4) == 0xa5a5a5a5
        if code is None:
            if mode == 'normal':
                assert all(read_word(e, CENTER + n * 4) == n * n for n in range(-299, 300))
                assert sum(op == 'write' and address == CENTER for op, address, _, _ in trace) == 2
            elif mode == 'already-current':
                assert trace == [('read', POINTER, 4, None)]
            elif mode == 'redirect-unmapped':
                assert len(faults) == 1 and faults[0][1:] == (UNMAPPED + 17 * 4, 4)
        return dict(final=dict(faults=faults, pointer=read_word(e, POINTER),
                               mirror17=read_word(e, CENTER - 17 * 4),
                               table_sha256=digest(e.mem_read(TABLE, 601 * 4)),
                               alternate_sha256=digest(e.mem_read(ALTERNATE - 1200, 2404))),
                    accesses=trace)

    def shading(self, code):
        first, second, output, palette = (HEAP + offset for offset in (0, 0x30, 0x80, 0x100))
        args = (first, 3, second, 4, output + 1, palette, 0x12345678)
        e = self.mapped(args, code, caller=True)
        e.mem_map(HEAP, 4096)
        e.mem_write(first, bytes(i for i in (0, 5, 255) for _ in range(3)))
        e.mem_write(second, bytes(i for i in (1, 32, 251, 255) for _ in range(3)))
        e.mem_write(output, b'\xa5' * 14)
        e.mem_write(palette, bytes(i for i in range(255, -1, -1) for _ in range(3)))
        e.mem_write(POINTER, words(0))
        e.mem_write(TABLE, bytes(601 * 4))
        e.mem_write(TABLE, words(0x12345678))
        e.mem_write(TABLE + 600 * 4, words(0x76543210))
        trace = []

        def write(_, access, address, width, value, data):
            if address == POINTER or TABLE <= address < TABLE + 601 * 4 or output <= address < output + 14:
                trace.append((address, width, value))

        e.hook_add(UC_HOOK_MEM_WRITE, write)
        assert not execute(e, SHADING, args)
        assert read_word(e, POINTER) == CENTER
        assert read_word(e, TABLE) == 0x12345678 and read_word(e, TABLE + 600 * 4) == 0x76543210
        result = bytes(e.mem_read(output, 14))
        assert result[0] == result[-1] == 0xa5
        if code is None:
            assert list(result[1:-1]) == [255 - (a + b) // 2 for a in (0, 5, 255) for b in (1, 32, 251, 255)]
        return dict(final=dict(table_sha256=digest(e.mem_read(TABLE, 601 * 4)), outputs=list(result[1:-1])),
                    accesses=trace)

    def compare(self, variants):
        results = []
        for mode in ('normal', 'already-current', 'redirect', 'interfere-with-square', 'redirect-unmapped'):
            original = self.square(None, mode)
            outcomes = {name: self.square(code, mode) for name, code in variants.items()}
            if mode == 'interfere-with-square':
                assert original['final']['mirror17'] == 0x12345678
                assert outcomes['arithmetic_mirror']['final']['mirror17'] == 17 * 17
            results.append(row(mode, original, outcomes))
        original = self.shading(None)
        outcomes = {name: self.shading(code) for name, code in variants.items()}
        assert outcomes['negative']['final']['outputs'] != original['final']['outputs']
        results.append(row('original-shading-caller', original, outcomes))
        return results


class PackingOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, PACKING, 61, 'c7c2d85ffd985343137e2d89bee0193091d6bc304ebb041e360202275906b7e5',
                         PRIMITIVE, PACKING_CALL, 326, 'fd2abfef167ef5b92074ef41c17478dd955591025afb3aad714da050a29704a3')

    def packing(self, code, guarded, caller):
        e = self.mapped((), code, caller=caller)
        e.mem_write(TEMPLATE, b'\x91' * 24)
        e.mem_write(BUCKETS, b'\x82' * BUCKET_BYTES)
        e.mem_write(HEAD, words(0x33112233))
        observed = BUCKET_GUARD - BUCKETS if guarded else BUCKET_BYTES
        if guarded:
            e.mem_unmap(BUCKET_GUARD, 4096)
        if caller:
            # Leave the real primitive initializer in place, with a modeled malloc.
            e.mem_map(HEAP, 4096)
            e.mem_write(MALLOC, b'\xc3')

            def allocate(engine, address, width, data):
                engine.reg_write(UC_X86_REG_EAX, HEAP)

            e.hook_add(UC_HOOK_CODE, allocate, begin=MALLOC, end=MALLOC)
        trace = []

        def write(_, access, address, width, value, data):
            if address == HEAD or TEMPLATE <= address < TEMPLATE + 24 or BUCKETS <= address < BUCKETS + BUCKET_BYTES:
                trace.append((address, width, value))

        e.hook_add(UC_HOOK_MEM_WRITE, write)
        entry = PRIMITIVE if caller else PACKING if code is None else CANDIDATE
        faults = execute(e, entry)
        template = bytes(e.mem_read(TEMPLATE, 24))
        buckets = bytes(e.mem_read(BUCKETS, observed))
        head = read_word(e, HEAD)
        if code is None:
            assert template == bytes(24) and buckets == bytes(observed)
            prefix = [(TEMPLATE + offset, 4, 0) for offset in (16, 20, 12, 0, 4, 8)]
            bucket_stores = [(BUCKETS + offset, 4, 0) for offset in range(0, observed, 4)]
            if guarded:
                assert len(faults) == 1 and faults[0][1:] == (BUCKET_GUARD, 4) and head == 0x33112233
                assert trace[:len(prefix + bucket_stores)] == prefix + bucket_stores
                assert all(address == BUCKET_GUARD for address, _, _ in trace[len(prefix + bucket_stores):])
            else:
                assert not faults and head == 0
                assert trace == prefix + bucket_stores + [(HEAD, 4, 0)]
        eax = e.reg_read(UC_X86_REG_EAX) if not faults and not caller else None
        return dict(final=dict(faults=faults, head=head, template=template.hex(),
                               bucket_sha256=digest(buckets), eax=eax), accesses=trace)

    def compare(self, variants):
        rows = []
        for label, guard, caller in [('packing', False, False), ('packing-guard', True, False),
                                     ('primitive-caller', False, True)]:
            original = self.packing(None, guard, caller)
            if label == 'packing':
                assert original['final']['eax'] == 0
            rows.append(row(label, original,
                            {name: self.packing(code, guard, caller) for name, code in variants.items()}))
        return rows
