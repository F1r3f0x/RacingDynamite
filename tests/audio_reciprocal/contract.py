"""Compare the complete reciprocal and its authenticated sample-envelope caller."""

import random
import struct

import pefile
from unicorn import (Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_INTR,
                     UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX,
                               UC_X86_REG_EDI, UC_X86_REG_EFLAGS, UC_X86_REG_EIP,
                               UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_FPCW,
                               UC_X86_REG_FPTAG)

from lisa_port_contract import digest
from matching_core import Coff
from windows_tracking import load_target

RVA, SYMBOL = 0x58240, '_Audio_ComputeReciprocal32'
CALLER_RVA, CALL_RVA = 0x59580, 0x5959E
CALLER_SYMBOL = '_Audio_BuildSampleEnvelope'
CANDIDATE, SAMPLE, PCM = 0x740000, 0x750000, 0x751000
STACK_BASE, STACK, STOP = 0x8F0000, 0x8FE000, 0x900000
NONVOLATILE = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
SAVED = (0xBABA0001, 0x51510002, 0xDADA0003, 0xBEBE0004)
RECIPROCAL_OFFSET, SHIFT_OFFSET, ENVELOPE_OFFSET = 0x58, 0x5C, 0x10
SAMPLE_SIZE = 96


def cases():
    divisors = set(range(65))
    for bit in range(32):
        power = 1 << bit
        divisors.update((power - 1, power, power + 1))
    divisors.update((0xFFFFFFFE, 0xFFFFFFFF))
    for divisor in sorted(divisors):
        yield f'divisor-{divisor:x}', dict(divisor=divisor)
    rng = random.Random(RVA)
    for index in range(256):
        divisor = rng.randrange(1 << (index % 32 + 1))
        yield f'random-{index}', dict(divisor=divisor)
    yield 'alternate-flags-and-x87', dict(divisor=0x80000000, flags=0x8D5, cw=0x027F)
    for width in (8, 16):
        for length in (0, 1, 64, 65, 129, 200, 257, 449):
            yield f'caller-{width}-{length}', dict(width=width, length=length)


class Oracle:
    def __init__(self, root):
        self.target, raw = load_target(root)
        assert digest(raw) == self.target['sha256'].lower()
        pe = pefile.PE(data=raw, fast_load=True)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.original = pe.get_data(RVA, 18)
        self.caller = pe.get_data(CALLER_RVA, 288)
        assert digest(self.original) == 'd8eee9bc4e5497d3cd1d69cec6a12fe3c6c1f452319e1579eee4f6c96ca177f4'
        assert digest(self.caller) == 'f434ed34b4d62e6a8b2e2b1bf23172fdc858d0020ff0fba5e351ebcc2460af76'
        call = CALL_RVA - CALLER_RVA
        assert self.caller[call] == 0xE8
        assert CALL_RVA + 5 + struct.unpack_from('<i', self.caller, call + 1)[0] == RVA

    def one(self, body, spec):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        primitive = self.base + RVA if body is None else CANDIDATE
        caller = self.base + CALLER_RVA if 'length' in spec else None
        code = self.original if body is None else body
        e.mem_map(primitive & ~0xFFF, 4096)
        e.mem_write(primitive, code)
        e.mem_map(STACK_BASE, STOP - STACK_BASE)
        e.mem_write(STACK_BASE, b'\xA5' * (STOP - STACK_BASE))

        if caller is not None:
            caller_code = bytearray(self.caller)
            if body is not None:
                # Redirect only the inventoried call to the tested primitive.
                struct.pack_into('<i', caller_code, CALL_RVA - CALLER_RVA + 1,
                                 primitive - (self.base + CALL_RVA + 5))
            e.mem_map(caller & ~0xFFF, 4096)
            e.mem_write(caller, bytes(caller_code))
            e.mem_map(SAMPLE, 8192)
            sample = bytearray(b'\xA5' * SAMPLE_SIZE)
            struct.pack_into('<Ii', sample, 0, PCM, spec['length'])
            struct.pack_into('<i', sample, 0x50, spec['width'])
            e.mem_write(SAMPLE, bytes(sample))
            pcm_pair = b'\xCE\x32' if spec['width'] == 8 else struct.pack('<hh', -500, 500)
            e.mem_write(PCM, pcm_pair * ((spec['length'] + 1) // 2))
            arg = SAMPLE
        else:
            arg = spec['divisor']
        e.mem_write(STACK, struct.pack('<II', STOP, arg))
        stack_before = bytes(e.mem_read(STACK, STOP - STACK))
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202 | spec.get('flags', 0))
        cw = spec.get('cw', 0x037F)
        e.reg_write(UC_X86_REG_FPCW, cw)
        e.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        for reg, word in zip(NONVOLATILE, SAVED):
            e.reg_write(reg, word)

        entries, interrupts, reads, writes = [], [], [], []

        def instruction(engine, address, size, _):
            if address == primitive:
                sp = engine.reg_read(UC_X86_REG_ESP)
                entries.append(struct.unpack('<I', engine.mem_read(sp + 4, 4))[0])
            assert (primitive <= address < address + size <= primitive + len(code)
                    or caller is not None and caller <= address < address + size <= caller + len(self.caller))

        def interrupt(engine, number, _):
            address = engine.reg_read(UC_X86_REG_EIP)
            assert number == 0 and primitive <= address < primitive + len(code)
            interrupts.append(number)
            engine.emu_stop()

        def read(_, access, address, size, value, data):
            if SAMPLE <= address < address + size <= SAMPLE + SAMPLE_SIZE or PCM <= address < address + size <= PCM + 4096:
                reads.append((address - SAMPLE, size, len(writes)))
            else:
                assert STACK_BASE <= address < address + size <= STOP

        def write(_, access, address, size, value, data):
            if SAMPLE <= address < address + size <= SAMPLE + SAMPLE_SIZE:
                writes.append((address - SAMPLE, size, value & ((1 << (8 * size)) - 1), len(reads)))
            else:
                assert STACK_BASE <= address < address + size <= STACK

        e.hook_add(UC_HOOK_CODE, instruction)
        e.hook_add(UC_HOOK_INTR, interrupt)
        e.hook_add(UC_HOOK_MEM_READ, read)
        e.hook_add(UC_HOOK_MEM_WRITE, write)
        e.emu_start(caller if caller is not None else primitive, STOP, count=30000)
        assert len(entries) == 1
        divisor = entries[0]
        if caller is not None:
            # The caller uses signed truncation. All fixture lengths are nonnegative.
            assert divisor == max(0, (spec['length'] - 1) // 64)
        else:
            assert divisor == spec['divisor']
        assert e.reg_read(UC_X86_REG_FPCW) == cw and e.reg_read(UC_X86_REG_FPTAG) == 0xFFFF
        assert bytes(e.mem_read(STACK, STOP - STACK)) == stack_before
        assert interrupts == ([0] if divisor == 0 else [])
        if interrupts:
            outcome = dict(termination='integer-divide-error', return_word=None)
        else:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert tuple(e.reg_read(reg) for reg in NONVOLATILE) == SAVED
            outcome = dict(termination='return', return_word=e.reg_read(UC_X86_REG_EAX))
        outcome.update(divisor=divisor, reads=reads, writes=writes)
        if caller is not None:
            outcome['sample'] = bytes(e.mem_read(SAMPLE, SAMPLE_SIZE)).hex()
        return outcome

    def compare(self, variants):
        rows = []
        for label, spec in cases():
            original = self.one(None, spec)
            divisor = original['divisor']
            expected = None if divisor == 0 else (1 << 32) // divisor & 0xFFFFFFFF
            if 'length' not in spec:
                assert original['return_word'] == expected
                assert original['reads'] == original['writes'] == []
            elif divisor == 0:
                assert original['reads'] == [(4, 4, 0)] and original['writes'] == []
            else:
                assert original['return_word'] == 1
                writes = original['writes']
                assert writes[0] == (RECIPROCAL_OFFSET, 4, expected, 2)
                assert writes[1][0:2] == (SHIFT_OFFSET, 4)
                assert [event[:2] for event in writes[2:]] == [(ENVELOPE_OFFSET + i, 1) for i in range(64)]
            outcomes = {}
            for name, body in variants.items():
                actual = self.one(body, spec)
                outcomes[name] = dict(final_equal=actual == original,
                    ordered_writes_equal=actual['writes'] == original['writes'],
                    return_word=actual['return_word'], termination=actual['termination'])
            rows.append(dict(case=label, inputs=spec, expected=expected, original=original, comparisons=outcomes))
        return rows


def body(raw):
    code, refs = Coff(raw).function(SYMBOL)
    if refs:
        raise ValueError('Unexpected runtime or data dependency in reciprocal')
    return code
