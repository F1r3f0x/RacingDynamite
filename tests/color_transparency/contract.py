"""Compare authentic transparency stores, guarded prefixes, and race setup."""
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_ERR_WRITE_UNMAPPED,
                     UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_WRITE_UNMAPPED)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_EDI,
                               UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_EFLAGS)

from lisa_port_contract import digest
from windows_tracking import load_target

RVA, CALLER_RVA, CALL_RVA = 0x2940, 0x1B400, 0x1B445
ALLOCATOR, STOP, STACK = 0x45AFB0, 0x820000, 0x8FE800
MAPPING, CANDIDATE = 0x600000, 0x740000
POOL, COUNTER, TABLE, SHADE, PUBLISHED, ACTIVE_SHADE = (
    0x55307C, 0x494980, 0x563CF8, 0x5DFE64, 0x63C5B4, 0x63C5F4
)
GLOBALS = ((POOL, 3), (COUNTER, 0x300), (TABLE, 0x1111),
           (SHADE, 0x2222), (PUBLISHED, 0x3333), (ACTIVE_SHADE, 0x4444))
PRESERVED = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
REGISTERS = (0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00)
FULL_TABLE = bytes(range(256)) + b''.join(bytes([source]) * 256 for source in range(1, 256))
FULL_STORES = 256 * (1 + 255 * 2)


class StoreTrace:
    def __init__(self, start):
        self.start = start
        self.data = bytearray()

    def __len__(self):
        return len(self.data) // 5

    def append(self, address, size, value):
        assert size == 1
        self.data.extend(struct.pack('<IB', address - self.start, value & 0xff))

    def result(self):
        return dict(stores=len(self), trace_sha256=digest(self.data))


def machine(arguments=()):
    e = Uc(UC_ARCH_X86, UC_MODE_32)
    e.mem_map(STACK & ~4095, 4096)
    inputs = struct.pack('<' + 'I' * (1 + len(arguments)), STOP, *arguments)
    e.mem_write(STACK, inputs)
    e.reg_write(UC_X86_REG_ESP, STACK)
    e.reg_write(UC_X86_REG_EFLAGS, 0x202)
    for reg, value in zip(PRESERVED, REGISTERS):
        e.reg_write(reg, value)
    return e, inputs


def check_return(e, inputs):
    assert e.reg_read(UC_X86_REG_EIP) == STOP
    assert e.reg_read(UC_X86_REG_ESP) == STACK + 4
    assert e.mem_read(STACK, len(inputs)) == inputs
    assert tuple(e.reg_read(reg) for reg in PRESERVED) == REGISTERS
    assert e.reg_read(UC_X86_REG_EFLAGS) & 0x400 == 0


def compare(expected, actual):
    return dict(final_equal=actual['final'] == expected['final'],
                ordered_writes_equal=actual['ordered'] == expected['ordered'], **actual)


class Oracle:
    def __init__(self, root):
        self.target, image = load_target(root)
        pe = pefile.PE(data=image, fast_load=True)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.original = pe.get_data(RVA, 45)
        self.caller_code = pe.get_data(CALLER_RVA, 102)
        assert digest(self.original) == 'b0067a50ab37b05f40249872c0edae15113ac4d20b3c3325d44aea54f6f53496'
        assert digest(self.caller_code) == '7f87649dac7f01cff687c6e097aa407a63e05eeaebed14d85850814e2457a762'
        call = CALL_RVA - CALLER_RVA
        assert self.caller_code[call] == 0xE8
        assert CALL_RVA + 5 + struct.unpack_from('<i', self.caller_code, call + 1)[0] == RVA

    def leaf(self, body, pad, guarded, original=False):
        table = MAPPING + pad
        extent = 0x10000 if guarded else 0x11000
        e, inputs = machine((table,))
        entry = self.base + RVA if original else CANDIDATE
        e.mem_map(entry & ~4095, 4096)
        e.mem_write(entry, body)
        e.mem_map(MAPPING, extent)
        e.mem_write(MAPPING, b'\xa5' * extent)
        trace, faults = StoreTrace(table), []

        def write(_, access, address, size, value, data):
            if MAPPING <= address < MAPPING + extent:
                assert table <= address < table + 65536 and address + size <= MAPPING + extent
                trace.append(address, size, value)
            else:
                # Unicorn reports attempted unmapped writes to the ordinary hook as well.
                assert (guarded and MAPPING + extent <= address < table + 65536
                        or STACK - 2048 <= address < address + size <= STACK)

        def read(_, access, address, size, value, data):
            assert STACK - 2048 <= address < address + size <= STACK + len(inputs)

        def unmapped(_, access, address, size, value, data):
            faults.append((address - table, size))
            return False

        e.hook_add(UC_HOOK_MEM_WRITE, write)
        e.hook_add(UC_HOOK_MEM_READ, read)
        e.hook_add(UC_HOOK_MEM_WRITE_UNMAPPED, unmapped)
        try:
            e.emu_start(entry, STOP, count=1_000_000)
        except UcError as exc:
            if exc.errno != UC_ERR_WRITE_UNMAPPED or not guarded:
                raise
        if guarded:
            assert faults == [(extent - pad, 1)]
            assert entry <= e.reg_read(UC_X86_REG_EIP) < entry + len(body)
        else:
            assert not faults
            check_return(e, inputs)
        return dict(final=dict(memory_sha256=digest(e.mem_read(MAPPING, extent)), faults=faults),
                    ordered=trace.result())

    def caller(self, worker, raw, original=False):
        e, inputs = machine()
        start = self.base + CALLER_RVA
        leaf = self.base + RVA if original else CANDIDATE
        e.mem_map(start & ~4095, 4096)
        e.mem_map(leaf & ~4095, 4096)
        code = bytearray(self.caller_code)
        if not original:
            struct.pack_into('<i', code, CALL_RVA - CALLER_RVA + 1, leaf - (self.base + CALL_RVA + 5))
        e.mem_write(start, bytes(code))
        e.mem_write(leaf, worker)
        e.mem_map(ALLOCATOR & ~4095, 4096)
        e.mem_write(ALLOCATOR, b'\xC3')
        e.mem_map(raw & ~4095, 0x21000)
        for address in {a & ~4095 for a, _ in GLOBALS}:
            e.mem_map(address, 4096)
        for address, word in GLOBALS:
            e.mem_write(address, struct.pack('<I', word))

        aligned = (raw + 0xFFFF) & ~0xFFFF
        trace, global_writes, calls = StoreTrace(aligned), [], []
        global_addresses = {address for address, _ in GLOBALS}

        def allocate(engine, address, size, _):
            sp = engine.reg_read(UC_X86_REG_ESP)
            return_address, pool, count = struct.unpack('<III', engine.mem_read(sp, 12))
            assert return_address == 0x41B410 and (pool, count) == (3, 0x20000)
            calls.append(('calloc', pool, count))
            engine.reg_write(UC_X86_REG_EAX, raw)

        def fill(engine, address, size, _):
            sp = engine.reg_read(UC_X86_REG_ESP)
            return_address, pointer = struct.unpack('<II', engine.mem_read(sp, 8))
            assert return_address == self.base + CALL_RVA + 5 and pointer == aligned
            calls.append(('fill', pointer, len(global_writes)))

        def write(_, access, address, size, value, data):
            if address in global_addresses:
                assert size == 4
                global_writes.append((address, value, len(trace)))
            elif aligned <= address < aligned + 65536:
                trace.append(address, size, value)
            else:
                assert STACK - 2048 <= address < address + size <= STACK

        e.hook_add(UC_HOOK_CODE, allocate, begin=ALLOCATOR, end=ALLOCATOR)
        e.hook_add(UC_HOOK_CODE, fill, begin=leaf, end=leaf)
        e.hook_add(UC_HOOK_MEM_WRITE, write)
        e.emu_start(start, STOP, count=1_000_000)
        check_return(e, inputs)
        assert calls == [('calloc', 3, 0x20000), ('fill', aligned, 4)]
        return dict(final=dict(allocation_sha256=digest(e.mem_read(raw, 0x20000)),
                               globals=[struct.unpack('<I', e.mem_read(a, 4))[0] for a, _ in GLOBALS]),
                    ordered=dict(calls=calls, global_writes=global_writes, **trace.result()))

    def compare(self, bodies):
        rows = []
        for pad, guarded, stores in ((0, False, FULL_STORES), (31, False, FULL_STORES),
                                     (1, True, 130814), (4096, True, 479)):
            original = self.leaf(self.original, pad, guarded, original=True)
            assert original['ordered']['stores'] == stores
            if not guarded:
                filled = b'\xa5' * pad + FULL_TABLE + b'\xa5' * (0x11000 - pad - len(FULL_TABLE))
                assert original['final']['memory_sha256'] == digest(filled)
            comparisons = {name: compare(original, self.leaf(code, pad, guarded))
                           for name, code in bodies.items()}
            rows.append(dict(case=f'leaf-{pad}-{"guarded" if guarded else "complete"}',
                             original=original, comparisons=comparisons))
        for raw in (0x900000, 0x900100, 0x90FFFF):
            original = self.caller(self.original, raw, original=True)
            aligned = (raw + 0xFFFF) & ~0xFFFF
            pad = aligned - raw
            assert original['final']['allocation_sha256'] == digest(
                bytes(pad) + FULL_TABLE + bytes(0x10000 - pad))
            assert original['ordered']['global_writes'] == [
                (TABLE, raw, 0), (COUNTER, 0x20300, 0), (TABLE, raw, 0), (TABLE, aligned, 0),
                (PUBLISHED, aligned, FULL_STORES), (ACTIVE_SHADE, 0x2222, FULL_STORES)]
            comparisons = {name: compare(original, self.caller(code, raw)) for name, code in bodies.items()}
            rows.append(dict(case=f'race-initializer-{raw:x}', original=original, comparisons=comparisons))
        for row in rows:
            assert not row['comparisons']['negative']['final_equal'], row['case']
            collapsed = row['comparisons']['skip_intermediate']
            assert collapsed['final_equal'] and not collapsed['ordered_writes_equal'], row['case']
        return rows
