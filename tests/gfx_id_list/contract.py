"""Differential effects of caller-owned resource ID array growth.

The original and each complete-owner candidate run with the same ordinary RAM,
stack arguments and explicit allocation/free service boundaries. Read order and
caller-clobbered registers are diagnostic, rather than cdecl outputs.
"""
import hashlib
import json
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE,
                     UC_HOOK_MEM_WRITE, UC_HOOK_MEM_INVALID, UC_PROT_READ,
                     UC_MEM_WRITE_UNMAPPED, UC_MEM_WRITE_PROT)
from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX,
    UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EBX, UC_X86_REG_ESI,
    UC_X86_REG_EDI, UC_X86_REG_EBP, UC_X86_REG_EFLAGS, UC_X86_REG_FPCW,
    UC_X86_REG_FPTAG)

SYMBOL = '_Gfx_AppendResourceId'
RVA = 0x636B0
ORIGINAL_SIZE = 112
ORIGINAL_SHA = '0b814ea431eef4c5adc1064c32d592aac67920aef92a3ec704a143a47b9f1fef'
CANDIDATE = 0x740000
ARENA, ARENA_SIZE = 0x800000, 0x20000
RECORDS, COUNT, OLD, NEW, ALTERNATE = 0x800100, 0x801000, 0x808000, 0x810000, 0x818000
STACK, STOP = 0x8FE000, 0x8FFFF0
NONVOLATILE = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
sha = lambda data: hashlib.sha256(data).hexdigest()


def cases():
    for count in (0, 1, 49, 50, 51, 99, 100, 101, 150):
        yield f'count-{count}', dict(count=count)
    for count in (-1, -49, -50, -51, -99, -100, -2147483648, 2147483647):
        yield f'signed-count-{count}', dict(count=count)
    for word in (0, 0xFFFFFFFF, 0x80000000, 0x7FFFFFFF):
        yield f'raw-id-{word:x}', dict(count=50, id=word)
    for count in (0, 3, 53, -1):
        yield f'alloc-live-count-{count}', dict(count=50, alloc_count=count)
        yield f'free-live-count-{count}', dict(count=50, free_count=count)
    yield 'allocator-republishes-records', dict(count=50, alloc_records=ALTERNATE)
    yield 'free-republishes-records', dict(count=50, free_records=ALTERNATE)
    yield 'allocator-changes-old-first-word', dict(count=50, alloc_old_word=0xFACE0001)
    yield 'allocator-returns-old', dict(count=50, allocation=OLD)
    yield 'forward-overlap-destination-plus-word', dict(count=50, allocation=OLD+4)
    yield 'forward-overlap-destination-minus-word', dict(count=50, allocation=OLD-4)
    yield 'copy-shortens-aliased-count', dict(count=50, allocation=COUNT, first_word=3)
    yield 'copy-extends-aliased-count', dict(count=50, allocation=COUNT, first_word=53)
    yield 'append-overwrites-count-then-increments-live-word', dict(count=7, count_slot=True, id=0xFFFFFFFF)
    yield 'append-overwrites-records-cell', dict(count=5, records_slot=True, id=0xF00D1234)
    yield 'unaligned-cells-and-storage', dict(count=50, unaligned=True)
    yield 'zero-count-null-old', dict(count=0, old=0)
    yield 'allocator-null-zero-count', dict(count=0, allocation=0)
    yield 'allocator-null-copy-required', dict(count=50, allocation=0)
    yield 'source-page-end-copy-fault', dict(count=50, old=ARENA+ARENA_SIZE-8)
    yield 'destination-page-end-copy-fault', dict(count=50, allocation=ARENA+ARENA_SIZE-8)
    yield 'readonly-count-after-successful-store', dict(count=1, readonly_count=True)
    yield 'null-records-value-nongrowth', dict(count=1, old=0)
    yield 'arithmetic-flags-input', dict(count=50, flags=0x8D5)
    yield 'alternate-x87-control', dict(count=50, cw=0x027F)


class Oracle:
    def __init__(self, root):
        from verify_matching import address_correspondences
        from windows_tracking import inventory, load_target
        self.root = root
        self.target, raw = load_target(root)
        assert sha(raw) == self.target['sha256'].lower()
        pe = pefile.PE(data=raw, fast_load=True)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.image = pe.get_memory_mapped_image()
        self.image_size = (pe.OPTIONAL_HEADER.SizeOfImage+4095) & ~4095
        original = pe.get_data(RVA, ORIGINAL_SIZE)
        assert sha(original) == ORIGINAL_SHA
        self.entry = self.base + RVA
        self.mapped = address_correspondences(root, self.target, inventory(root),
            json.loads((root/'decomp/matching.json').read_bytes())['global_symbols'])
        self.services = {}
        # These are the two actual CALL operands in the authenticated body.
        for offset, symbol in ((41, '_Gfx_AllocBytes'), (77, '_Gfx_FreeBytes')):
            assert original[offset] == 0xE8
            destination = self.entry+offset+5+struct.unpack_from('<i', original, offset+1)[0]
            assert destination == self.mapped[symbol]
            self.services[destination] = symbol

    def linked_body(self, raw):
        from matching_core import Coff
        obj = Coff(raw)
        code, refs = obj.function(SYMBOL)
        out = bytearray(code)
        bound = {**self.mapped, **obj.code_labels(SYMBOL, CANDIDATE)}
        for offset, name, kind in refs:
            assert kind in (6, 20) and name in bound
            value = struct.unpack_from('<I', out, offset)[0]+bound[name]
            if kind == 20:
                value -= CANDIDATE+offset+4
            struct.pack_into('<I', out, offset, value & 0xFFFFFFFF)
        return bytes(out)

    def one(self, body, spec):
        u = Uc(UC_ARCH_X86, UC_MODE_32)
        u.mem_map(self.base, self.image_size)
        u.mem_write(self.base, self.image)
        u.mem_map(ARENA, ARENA_SIZE)
        u.mem_write(ARENA, b'\xA5'*ARENA_SIZE)
        u.mem_map(0x8F0000, 0x10000)
        u.mem_write(0x8F0000, b'\xA5'*0x10000)
        if body is not None:
            assert len(body) < 4096
            u.mem_map(CANDIDATE, 4096)
            u.mem_write(CANDIDATE, body)
        def put(address, word):
            u.mem_write(address, struct.pack('<I', word & 0xFFFFFFFF))
        def get(address):
            return int.from_bytes(u.mem_read(address, 4), 'little')
        def visible(address, size):
            return (self.base <= address < address+size <= self.base+self.image_size or
                    ARENA <= address < address+size <= ARENA+ARENA_SIZE)
        old = spec.get('old', OLD)
        records = RECORDS
        count = COUNT
        if spec.get('unaligned'):
            old += 1; records += 1; count += 1
        length = spec.get('count', 1)
        allocation = spec.get('allocation', NEW)
        # Gfx_AllocBytes(0) returns NULL without calling malloc.
        if ((length*4+200) & 0xFFFFFFFF) == 0:
            allocation = 0
        for i in range(256):
            put(OLD+4*i, 0x11000000+i)
        if old and visible(old, 4):
            put(old, spec.get('first_word', 0x11000000))
        if spec.get('count_slot'):
            count = old+4*length
        if spec.get('records_slot'):
            records = old+4*length
        put(records, old); put(count, length)
        put(STACK, STOP); put(STACK+4, records); put(STACK+8, count)
        put(STACK+12, spec.get('id', 0xABCD1234))
        u.reg_write(UC_X86_REG_ESP, STACK)
        saved = [0x11111000+i for i in range(4)]
        for register, word in zip(NONVOLATILE, saved):
            u.reg_write(register, word)
        u.reg_write(UC_X86_REG_EFLAGS, 0x202 | spec.get('flags', 0))
        cw = spec.get('cw', 0x037F)
        u.reg_write(UC_X86_REG_FPCW, cw); u.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        if spec.get('readonly_count'):
            u.mem_protect(count & ~4095, 4096, UC_PROT_READ)
        events, writes = [], []
        fault = None
        def observe(address, size, value):
            if visible(address, size):
                word = value & ((1 << (size*8))-1)
                event = ['write', address, size, word]
                writes.append(event); events.append(event)
            elif not 0x8F0000 <= address < address+size <= 0x900000:
                # A possible faulting output is checked by the invalid-memory hook.
                return
        u.hook_add(UC_HOOK_MEM_WRITE,
            lambda engine, access, address, size, value, data: observe(address, size, value))
        def model_word(address, value):
            put(address, value); observe(address, 4, value)
        def invalid(engine, access, address, size, value, data):
            nonlocal fault
            fault = ['memory', access, address, size]
            # Unicorn calls the write hook before rejecting a protected write.
            # It is an attempted operation, not a committed visible side effect.
            if (access in (UC_MEM_WRITE_UNMAPPED, UC_MEM_WRITE_PROT) and writes
                    and writes[-1][1:3] == [address, size]):
                event = writes.pop()
                assert events[-1] is event
                events.pop()
            return False
        u.hook_add(UC_HOOK_MEM_INVALID, invalid)
        def code(engine, address, size, data):
            name = self.services.get(address)
            if name is None:
                start = self.entry if body is None else CANDIDATE
                if not start <= address < start+(ORIGINAL_SIZE if body is None else len(body)):
                    raise ValueError(f'Unmodeled execution at {address:#x}')
                return
            sp = u.reg_read(UC_X86_REG_ESP)
            argument = get(sp+4)
            events.append(['call', name, argument, get(records), get(count)])
            prefix = 'alloc' if name == '_Gfx_AllocBytes' else 'free'
            if prefix+'_count' in spec:
                model_word(count, spec[prefix+'_count'])
            if prefix+'_records' in spec:
                model_word(records, spec[prefix+'_records'])
            if prefix+'_old_word' in spec:
                model_word(old, spec[prefix+'_old_word'])
            u.reg_write(UC_X86_REG_EAX, allocation if prefix == 'alloc' else 0xDEADBEEF)
            u.reg_write(UC_X86_REG_ECX, 0x22222000)
            u.reg_write(UC_X86_REG_EDX, 0x33333000)
            u.reg_write(UC_X86_REG_EFLAGS, 0x202 | (spec.get('flags', 0) ^ 0x845))
            u.reg_write(UC_X86_REG_EIP, get(sp)); u.reg_write(UC_X86_REG_ESP, sp+4)
        u.hook_add(UC_HOOK_CODE, code)
        try:
            u.emu_start(self.entry if body is None else CANDIDATE, STOP, count=25000)
        except UcError:
            if fault is None:
                raise
        if fault is None:
            assert u.reg_read(UC_X86_REG_EIP) == STOP, 'Instruction limit reached'
            assert u.reg_read(UC_X86_REG_ESP) == STACK+4
            assert [u.reg_read(r) for r in NONVOLATILE] == saved
        assert u.reg_read(UC_X86_REG_FPCW) == cw and u.reg_read(UC_X86_REG_FPTAG) == 0xFFFF
        result = dict(image=sha(u.mem_read(self.base, self.image_size)),
            arena=sha(u.mem_read(ARENA, ARENA_SIZE)), termination=fault or ['return'], events=events)
        return result, writes, u

    def compare(self, variants):
        rows = []
        for label, spec in cases():
            original, ordered, reference = self.one(None, spec)
            outcomes = {}
            for name, body in variants.items():
                result, writes, candidate = self.one(body, spec)
                addresses = sorted({a+i for _, a, n, v in ordered+writes for i in range(n)})
                different = next((a for a in addresses if reference.mem_read(a, 1) != candidate.mem_read(a, 1)), None)
                outcomes[name] = dict(final_equal=result == original, ordered_writes_equal=writes == ordered,
                    first_different_byte=hex(different) if different is not None else None)
                if result != original:
                    outcomes[name]['actual'] = result
            rows.append(dict(case=label, inputs=spec, original=original, comparisons=outcomes))
        return rows
