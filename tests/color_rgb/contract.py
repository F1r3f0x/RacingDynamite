"""Replay authenticated RGB arithmetic and one full palette-table caller per leaf."""

import hashlib
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.x86_const import (UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_EDI, UC_X86_REG_EFLAGS,
                               UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP)

from windows_tracking import load_target

PAIR_RVA, INTERPOLATE_RVA = 0x2810, 0x2850
SHADING_RVA, SHADING_CALL = 0x2320, 0x2364
BLEND_RVA, BLEND_CALL = 0x2450, 0x2497
AREA, SIZE, LEAF_STACK, STOP = 0x600000, 0x4000, 0x8FE800, 0x940000
PALETTE, TABLE, CALLER_STACK = 0x900000, 0x910000, 0x932800
CANDIDATE = 0x740000
PRESERVED = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
VALUES = (0x11223344, 0x55667788, 0x99AABBCC, 0xDDEEFF00)
PALETTE_BYTES = b''.join(bytes([i]) * 3 for i in range(256))
FIRST, SECOND = (0, 5, 255), (1, 32, 251, 255)
DATA = bytes((i * 31 + 47) & 255 for i in range(SIZE))
ALPHAS = (0, 1, 127, 128, 255, 256, 257, -1, -257, -(1 << 31), (1 << 31) - 1)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def stack(e, start, args):
    e.mem_map(start & ~4095, 4096)
    e.mem_write(start, struct.pack('<' + 'I' * (1 + len(args)), STOP, *args))
    e.reg_write(UC_X86_REG_ESP, start)
    e.reg_write(UC_X86_REG_EFLAGS, 0x202)
    for reg, value in zip(PRESERVED, VALUES):
        e.reg_write(reg, value)


def check_return(e, start):
    assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == start + 4
    assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES
    assert e.reg_read(UC_X86_REG_EFLAGS) & 0x400 == 0


def signed32(bits):
    bits &= 0xffffffff
    return bits - (1 << 32) if bits >= (1 << 31) else bits


def quotient(first, second, alpha):
    if alpha is None:
        return (first + second) // 2
    weighted = signed32(second * alpha + first * (256 - alpha))
    magnitude = abs(weighted) // 256
    return -magnitude if weighted < 0 else magnitude


def compare(expected, actual):
    return dict(final_equal=expected['final'] == actual['final'],
                ordered_writes_equal=expected['accesses'] == actual['accesses'], **actual)


def leaf(code, entry, first, second, output, alpha):
    e = Uc(UC_ARCH_X86, UC_MODE_32)
    e.mem_map(entry & ~4095, 4096)
    e.mem_write(entry, code)
    e.mem_map(AREA, SIZE)
    e.mem_write(AREA, DATA)
    args = [first, second, output]
    if alpha is not None:
        args.append(alpha & 0xffffffff)
    stack(e, LEAF_STACK, args)
    initial = bytes(e.mem_read(LEAF_STACK, 64))
    events, faults = [], []

    def access(_, access, address, size, value, op):
        if (AREA <= address < AREA + SIZE or op == 'write' and LEAF_STACK < address < LEAF_STACK + 64
                or alpha is not None and op == 'read' and address == LEAF_STACK + 16):
            events.append((op, address, size, value & ((1 << (size * 8)) - 1) if op == 'write' else None))

    def fault(_, access, address, size, value, data):
        faults.append((access, address, size))
        return False

    e.hook_add(UC_HOOK_MEM_READ, access, 'read')
    e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
    e.hook_add(UC_HOOK_MEM_INVALID, fault)
    try:
        e.emu_start(entry, STOP, count=1000)
    except UcError:
        if not faults:
            raise
    caller_stack = bytes(e.mem_read(LEAF_STACK, 64))
    result = None
    if faults:
        assert entry <= e.reg_read(UC_X86_REG_EIP) < entry + len(code)
    else:
        check_return(e, LEAF_STACK)
        if output != LEAF_STACK + 16:
            assert caller_stack == initial
        result = struct.unpack('<iii', e.mem_read(output, 12))
    return dict(final=dict(memory_sha256=digest(e.mem_read(AREA, SIZE)),
                           stack=caller_stack.hex(), faults=faults, rgb=result), accesses=events)


class Oracle:
    def __init__(self, root, interpolate):
        self.interpolate = interpolate
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.image_size = pe.OPTIONAL_HEADER.SizeOfImage
        self.image = pe.get_memory_mapped_image()
        if interpolate:
            self.rva, extent, leaf_digest = (INTERPOLATE_RVA, 76,
                '10ead6889bae13d707c2b3c96f08f472272805ccd1615509f36197e2e7ff09f0')
            self.caller, self.call, caller_digest = (BLEND_RVA, BLEND_CALL,
                '67ce006733796703862100d8adfcaf057717988b20ef37ec2661c48305569dff')
        else:
            self.rva, extent, leaf_digest = (PAIR_RVA, 59,
                'c5cf96021b3a7ef3131185ee5dda8a10e19733ee31c6aa6925763ebe5e68f0e2')
            self.caller, self.call, caller_digest = (SHADING_RVA, SHADING_CALL,
                '03ed03dd8b17052cf4dffaee05ecd4b2fc7b3b5dac6dc15340a396e6cff0215a')
        self.original = pe.get_data(self.rva, extent)
        assert digest(self.original) == leaf_digest
        assert digest(pe.get_data(self.caller, 142)) == caller_digest
        opcode, displacement = struct.unpack('<Bi', pe.get_data(self.call, 5))
        assert opcode == 0xE8 and self.call + 5 + displacement == self.rva

    def caller_case(self, code):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(self.base, self.image_size)
        e.mem_write(self.base, self.image)
        if code is not None:
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, code)
            address = self.base + self.call
            e.mem_write(address + 1, struct.pack('<i', CANDIDATE - (address + 5)))

        e.mem_map(PALETTE, 4096)
        e.mem_write(PALETTE, PALETTE_BYTES)
        e.mem_map(TABLE, 0x11000)
        out = TABLE + 1
        if self.interpolate:
            columns, rows, alpha = 256, 256, 128
            args = (PALETTE, out, alpha)
            expected = bytes(quotient(col, row, alpha) for col in range(columns) for row in range(rows))
        else:
            columns, rows = len(FIRST), len(SECOND)
            first, second = PALETTE + 0x400, PALETTE + 0x440
            e.mem_write(first, bytes(v for v in FIRST for _ in range(3)))
            e.mem_write(second, bytes(v for v in SECOND for _ in range(3)))
            args = (first, columns, second, rows, out, PALETTE, 0x12345678)
            expected = bytes(quotient(col, row, None) for col in FIRST for row in SECOND)

        size = columns * rows
        e.mem_write(TABLE, b'\xa5' * (size + 2))
        stack(e, CALLER_STACK, args)
        trace = bytearray()

        def write(_, access, address, width, value, data):
            assert out <= address < out + size and width == 1
            trace.extend(struct.pack('<IB', address - out, value & 255))

        e.hook_add(UC_HOOK_MEM_WRITE, write, begin=TABLE, end=out + size)
        e.emu_start(self.base + self.caller, STOP, timeout=60_000_000)
        check_return(e, CALLER_STACK)
        table = bytes(e.mem_read(TABLE, size + 2))
        assert table[0] == table[-1] == 0xa5
        assert bytes(e.mem_read(PALETTE, len(PALETTE_BYTES))) == PALETTE_BYTES
        assert len(trace) == size * 5
        if code is None:
            assert table[1:-1] == expected
            ordered = (row + col * rows for row in range(rows) for col in range(columns))
            assert trace == b''.join(struct.pack('<IB', index, expected[index]) for index in ordered)
        return dict(final=dict(table_sha256=digest(table)), accesses=dict(stores=size, sha256=digest(trace)))

    def compare(self, variants):
        cases = dict(plain=(AREA + 0x20, AREA + 0x41, AREA + 0x1000),
            unaligned=(AREA + 0x20, AREA + 0x41, AREA + 0x1003),
            first_input_alias=(AREA + 0x1001, AREA + 0x41, AREA + 0x1000),
            second_input_alias=(AREA + 0x20, AREA + 0x1001, AREA + 0x1000),
            both_inputs_alias=(AREA + 0x1000, AREA + 0x1001, AREA + 0x1000),
            first_input_fault=(AREA + SIZE - 1, AREA + 0x41, AREA + 0x1000),
            second_input_fault=(AREA + 0x20, AREA + SIZE - 1, AREA + 0x1000),
            output_fault=(AREA + 0x20, AREA + 0x41, AREA + SIZE - 4))
        if self.interpolate:
            cases['alpha_slot_feedback'] = (AREA + 0x20, AREA + 0x41, LEAF_STACK + 16)
        results = []
        for alpha in ALPHAS if self.interpolate else (None,):
            for label, args in cases.items():
                original = leaf(self.original, self.base + self.rva, *args, alpha)
                if label == 'plain':
                    first, second, _ = args
                    assert original['final']['rgb'] == tuple(
                        quotient(DATA[first - AREA + i], DATA[second - AREA + i], alpha) for i in range(3))
                variants_for_case = {name: compare(original, leaf(body, CANDIDATE, *args, alpha))
                                     for name, body in variants.items()}
                results.append(dict(case=f'{label}-{alpha}', original=original, comparisons=variants_for_case))

        if self.interpolate:
            assert all(not row['comparisons']['cached_alpha']['ordered_writes_equal'] for row in results)
            assert any(not row['comparisons']['cached_alpha']['final_equal']
                       for row in results if row['case'].startswith('alpha_slot_feedback-'))
        original = self.caller_case(None)
        caller_results = {name: compare(original, self.caller_case(body)) for name, body in variants.items()}
        assert not caller_results['negative']['final_equal']
        results.append(dict(case='game-caller', original=original, comparisons=caller_results))
        return results
