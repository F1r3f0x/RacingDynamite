"""Unsigned high product against the complete authenticated primitive and math."""
import hashlib
import random
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX,
    UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP,
    UC_X86_REG_EFLAGS, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

RVA, SIZE, SYMBOL = 0x65DC0, 15, '_Audio_MulHighU32'
CANDIDATE, HELPER, STACK, STOP = 0x740000, 0x750000, 0x8FE000, 0x8FFFF0
NONVOLATILE = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
sha = lambda data: hashlib.sha256(data).hexdigest()


def cases():
    edges = (0, 1, 2, 3, 0x7FFF, 0x8000, 0xFFFF, 0x10000, 0x10001,
             0x7FFFFFFF, 0x80000000, 0x80000001, 0xFFFF0000, 0xFFFFFFFE, 0xFFFFFFFF)
    for a in edges:
        for b in edges:
            yield f'edge-{a:x}-{b:x}', dict(a=a, b=b)
    for bit in range(32):
        for a in (0xFFFFFFFF, 0x80000000, 0xFFFF, 0xFFFF0000):
            b = 1 << bit
            yield f'bit-{bit}-left-{a:x}', dict(a=a, b=b)
            yield f'bit-{bit}-right-{a:x}', dict(a=b, b=a)
    rng = random.Random(0x65DC0)
    for index in range(1024):
        yield f'random-{index}', dict(a=rng.getrandbits(32), b=rng.getrandbits(32))
    yield 'arithmetic-flags', dict(a=0xFFFFFFFF, b=0xFFFFFFFF, flags=0x8D5)
    yield 'x87-control', dict(a=0x80000001, b=0xFFFF0000, cw=0x027F)


class Oracle:
    def __init__(self, root):
        from windows_tracking import load_target
        from runtime_abi import shift_helper
        self.target, raw = load_target(root)
        assert sha(raw) == self.target['sha256'].lower()
        pe = pefile.PE(data=raw, fast_load=True)
        self.entry = pe.OPTIONAL_HEADER.ImageBase+RVA
        self.page = self.entry & ~4095
        self.original_page = pe.get_data(RVA & ~4095, 4096)
        assert sha(pe.get_data(RVA, SIZE)) == '685e30da5d42aca759c963b9d861b896819d5a1b2ecae2913a3b3946cd6c5555'
        call = pe.get_data(0x6727B, 5)
        assert call[0] == 0xE8 and 0x467280+struct.unpack_from('<i', call, 1)[0] == self.entry
        self.helper, self.runtime = shift_helper(root)

    def linked_body(self, raw):
        from matching_core import Coff
        code, refs = Coff(raw).function(SYMBOL)
        out = bytearray(code)
        for offset, name, kind in refs:
            if (name, kind) != ('__aullshr', 20):
                raise ValueError('Unreviewed dependency of the C high product')
            value = struct.unpack_from('<I', out, offset)[0]+HELPER-CANDIDATE-offset-4
            struct.pack_into('<I', out, offset, value & 0xFFFFFFFF)
        return bytes(out)

    def one(self, body, spec):
        u = Uc(UC_ARCH_X86, UC_MODE_32)
        u.mem_map(self.page, 4096); u.mem_write(self.page, self.original_page)
        u.mem_map(0x8F0000, 0x10000); u.mem_write(0x8F0000, b'\xA5'*0x10000)
        if body is not None:
            assert len(body) < 4096
            u.mem_map(CANDIDATE, 4096); u.mem_write(CANDIDATE, body)
            u.mem_map(HELPER, 4096); u.mem_write(HELPER, self.helper)
        u.mem_write(STACK, struct.pack('<III', STOP, spec['a'], spec['b']))
        before = sha(u.mem_read(STACK, 0x900000-STACK))
        u.reg_write(UC_X86_REG_ESP, STACK)
        saved = [0x11111000+i for i in range(4)]
        for reg, word in zip(NONVOLATILE, saved): u.reg_write(reg, word)
        u.reg_write(UC_X86_REG_EFLAGS, 0x202 | spec.get('flags', 0))
        cw = spec.get('cw', 0x037F)
        u.reg_write(UC_X86_REG_FPCW, cw); u.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        def code(engine, address, size, data):
            start = self.entry if body is None else CANDIDATE
            if not (start <= address < start+(SIZE if body is None else len(body))
                    or body is not None and HELPER <= address < HELPER+len(self.helper)):
                raise ValueError(f'Unmodeled execution {address:#x}')
        def write(engine, access, address, size, value, data):
            if not 0x8F0000 <= address < address+size <= STACK:
                raise ValueError(f'Unexpected caller-visible write {address:#x}')
        u.hook_add(UC_HOOK_CODE, code); u.hook_add(UC_HOOK_MEM_WRITE, write)
        u.emu_start(self.entry if body is None else CANDIDATE, STOP, count=128)
        assert u.reg_read(UC_X86_REG_EIP) == STOP and u.reg_read(UC_X86_REG_ESP) == STACK+4
        assert [u.reg_read(reg) for reg in NONVOLATILE] == saved
        assert u.reg_read(UC_X86_REG_FPCW) == cw and u.reg_read(UC_X86_REG_FPTAG) == 0xFFFF
        assert sha(u.mem_read(STACK, 0x900000-STACK)) == before
        return dict(return_word=u.reg_read(UC_X86_REG_EAX), caller_memory=before,
                    termination='return', data_writes=[])

    def compare(self, variants):
        rows = []
        for label, spec in cases():
            original = self.one(None, spec)
            expected = (spec['a']*spec['b']) >> 32
            assert original['return_word'] == expected
            outcomes = {}
            for name, body in variants.items():
                actual = self.one(body, spec)
                outcomes[name] = dict(final_equal=actual == original,
                    ordered_writes_equal=actual['data_writes'] == original['data_writes'],
                    return_word=actual['return_word'])
            rows.append(dict(case=label, inputs=spec, expected=expected, original=original, comparisons=outcomes))
        return rows
