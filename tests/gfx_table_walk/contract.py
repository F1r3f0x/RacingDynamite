"""Whole table-walker effects, volatile data access and ordinary cdecl ABI."""
import hashlib
import json
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE,
    UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_INVALID,
    UC_PROT_NONE, UC_PROT_READ, UC_MEM_WRITE_UNMAPPED, UC_MEM_WRITE_PROT)
from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX,
    UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EBX, UC_X86_REG_ESI,
    UC_X86_REG_EDI, UC_X86_REG_EBP, UC_X86_REG_EFLAGS, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

TARGETS = {
    'free': (0x5F5F0, 79, '_Gfx_FreeTrackedBytes', 'c4499469be60139e28e93a4ac0b5ecc0dd76c22e521d6dffd7232229aff1b441'),
    'next': (0x5F770, 61, '_Gfx_NextOccupiedResourceId', 'd43565404569f7dacaeea3e9623f4bb27856f8afe9dc3cd0fcb47cb39200c053'),
}
ARENA, ARENA_SIZE, CONTROL, TABLE, POINTER = 0x800000, 0x20000, 0x800100, 0x808000, 0x818000
CANDIDATE, STACK, STOP = 0x740000, 0x8FE000, 0x8FFFF0
NONVOLATILE = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
sha = lambda data: hashlib.sha256(data).hexdigest()


def cases(kind):
    if kind == 'next':
        for capacity in (-1, 0, 1, 4):
            for current in range(-2, 6):
                for mask in (0, 1, 2, 8, 10, 15):
                    yield f'capacity-{capacity}-current-{current}-mask-{mask}', dict(capacity=capacity, current=current, mask=mask)
        for current, capacity in ((-2147483648, 2147483647), (2147483647, 2147483647), (2147483646, 2147483647)):
            yield f'extreme-{current}-{capacity}', dict(current=current, capacity=capacity, records=0)
        for word in (1, 0xFFFFFFFF, 0x80000000):
            yield f'raw-occupied-word-{word:x}', dict(capacity=4, current=0, mask=2, word=word)
        for capacity in (0, 1, 4):
            yield f'guarded-records-field-capacity-{capacity}', dict(control=ARENA+ARENA_SIZE-12, capacity=capacity, current=0)
        yield 'negative-still-reads-unmapped-control', dict(control=0, current=-1)
        yield 'negative-skips-unmapped-records-field', dict(control=ARENA+ARENA_SIZE-12, capacity=4, current=-1)
        yield 'null-records-following-slot', dict(records=0, capacity=4, current=0)
        yield 'records-page-end', dict(records=ARENA+ARENA_SIZE-4, capacity=4, current=0)
        yield 'wrapped-next-word-address', dict(records=0xFFFFFFFC, capacity=2, current=0, low_word=1)
        yield 'unaligned-control-and-table', dict(control=CONTROL+1, records=TABLE+1, capacity=4, current=0, mask=8)
        yield 'arithmetic-flags', dict(capacity=4, current=0, mask=2, flags=0x8D5)
        yield 'x87-control', dict(capacity=4, current=0, mask=2, cw=0x027F)
    else:
        yield 'null-before-protected-control', dict(pointer=0, protect_control=True)
        yield 'nonnull-protected-control', dict(protect_control=True)
        for capacity in (-2147483648, -1, 0):
            yield f'signed-capacity-{capacity}', dict(capacity=capacity, records=0)
        for index in (0, 2, 7):
            for cursor in (0, 1, 2, 3, 9, -1, -2147483648, 2147483647):
                yield f'first-match-{index}-cursor-{cursor}', dict(matches=[index], cursor=cursor)
        yield 'unknown-pointer', dict(matches=[])
        yield 'first-duplicate-only', dict(matches=[2, 5], cursor=9)
        for cursor in (-2147483648, -1, 0, 2, 9, 2147483647):
            yield f'free-callback-cursor-{cursor}', dict(matches=[2, 5], free_cursor=cursor)
        yield 'free-callback-capacity', dict(matches=[2], free_capacity=-1)
        yield 'free-callback-records', dict(matches=[2], free_records=TABLE+128)
        yield 'null-records', dict(records=0)
        yield 'table-page-end-fault', dict(records=ARENA+ARENA_SIZE-8, matches=[])
        yield 'readonly-matching-slot', dict(matches=[2], readonly_records=True)
        yield 'clear-aliases-cursor', dict(alias='cursor')
        yield 'clear-aliases-capacity', dict(alias='capacity')
        yield 'clear-aliases-records', dict(alias='records')
        yield 'unaligned-table', dict(records=TABLE+1, matches=[2])
        yield 'arithmetic-flags', dict(matches=[2], flags=0x8D5)
        yield 'x87-control', dict(matches=[2], cw=0x027F)


class Oracle:
    def __init__(self, root, kind):
        from verify_matching import address_correspondences
        from windows_tracking import inventory, load_target
        self.kind = kind
        self.rva, self.size, self.symbol, original_sha = TARGETS[kind]
        self.target, raw = load_target(root)
        assert sha(raw) == self.target['sha256'].lower()
        pe = pefile.PE(data=raw, fast_load=True)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.image = pe.get_memory_mapped_image()
        self.image_size = (pe.OPTIONAL_HEADER.SizeOfImage+4095) & ~4095
        original = pe.get_data(self.rva, self.size)
        assert sha(original) == original_sha
        self.entry = self.base+self.rva
        self.mapped = address_correspondences(root, self.target, inventory(root),
            json.loads((root/'decomp/matching.json').read_bytes())['global_symbols'])
        self.control = self.mapped['_g_nativePrimitiveRecordControl']
        assert self.control == 0x51FC88
        self.free = self.mapped['_free']
        if kind == 'free':
            assert original[55] == 0xE8
            assert self.entry+60+struct.unpack_from('<i', original, 56)[0] == self.free
        else:
            for site in (0x45F6FA, 0x45F71A, 0x45F73A, 0x45F75A):
                call = pe.get_data(site-self.base, 5)
                assert call[0] == 0xE8 and site+5+struct.unpack_from('<i', call, 1)[0] == self.entry

    def linked_body(self, raw):
        from matching_core import Coff
        obj = Coff(raw); code, refs = obj.function(self.symbol); out = bytearray(code)
        bound = {**self.mapped, **obj.code_labels(self.symbol, CANDIDATE)}
        for offset, name, kind in refs:
            assert kind in (6, 20) and name in bound
            value = struct.unpack_from('<I', out, offset)[0]+bound[name]
            if kind == 20: value -= CANDIDATE+offset+4
            struct.pack_into('<I', out, offset, value & 0xFFFFFFFF)
        return bytes(out)

    def one(self, body, spec):
        u = Uc(UC_ARCH_X86, UC_MODE_32)
        u.mem_map(self.base, self.image_size); u.mem_write(self.base, self.image)
        u.mem_map(ARENA, ARENA_SIZE); u.mem_write(ARENA, b'\xA5'*ARENA_SIZE)
        u.mem_map(0x8F0000, 0x10000); u.mem_write(0x8F0000, b'\xA5'*0x10000)
        if body is not None:
            assert len(body) < 4096
            u.mem_map(CANDIDATE, 4096); u.mem_write(CANDIDATE, body)
        def visible(a, n=4):
            return (self.base <= a < a+n <= self.base+self.image_size or
                    ARENA <= a < a+n <= ARENA+ARENA_SIZE or
                    spec.get('low_word') is not None and 0 <= a < a+n <= 4096)
        def put(a, word): u.mem_write(a, struct.pack('<I', word & 0xFFFFFFFF))
        def get(a): return int.from_bytes(u.mem_read(a, 4), 'little')
        if 'low_word' in spec:
            u.mem_map(0, 4096); put(0, spec['low_word'])
        control = spec.get('control', CONTROL) if self.kind == 'next' else self.control
        capacity = spec.get('capacity', 8)
        records = spec.get('records', TABLE)
        pointer = spec.get('pointer', POINTER)
        cursor = spec.get('cursor', 9)
        if self.kind == 'free' and 'alias' in spec:
            offset = {'cursor': 0, 'capacity': 8, 'records': 12}[spec['alias']]
            records = control+offset
            if offset == 0: cursor = pointer
            elif offset == 8: capacity = pointer
            else: pointer = records
        for offset, value in ((0, cursor), (4, 0x11223344), (8, capacity), (12, records)):
            if control and visible(control+offset): put(control+offset, value)
        if self.kind == 'next':
            for index in range(8):
                address = (records+4*index) & 0xFFFFFFFF
                if visible(address) and not control <= address < control+16 and 'low_word' not in spec:
                    put(address, spec.get('word', 0xFFFFFFFF) if spec.get('mask', 0) & (1 << index) else 0)
            args = [spec.get('current', 0), control]
        else:
            for index in range(8):
                address = (records+4*index) & 0xFFFFFFFF
                if visible(address) and not control <= address < control+16:
                    put(address, pointer if index in spec.get('matches', [2]) else 0)
            args = [pointer]
        put(STACK, STOP)
        for index, value in enumerate(args): put(STACK+4+4*index, value)
        u.reg_write(UC_X86_REG_ESP, STACK)
        saved = [0x11111000+i for i in range(4)]
        for register, word in zip(NONVOLATILE, saved): u.reg_write(register, word)
        u.reg_write(UC_X86_REG_EFLAGS, 0x202 | spec.get('flags', 0))
        cw = spec.get('cw', 0x037F)
        u.reg_write(UC_X86_REG_FPCW, cw); u.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        if spec.get('protect_control'): u.mem_protect(control & ~4095, 4096, UC_PROT_NONE)
        if spec.get('readonly_records'): u.mem_protect(records & ~4095, 4096, UC_PROT_READ)
        events, writes, fault = [], [], None
        def observe(a, n, value):
            if visible(a, n):
                event = ['write', a, n, value & ((1 << (8*n))-1)]
                events.append(event); writes.append(event)
        u.hook_add(UC_HOOK_MEM_READ, lambda engine, access, a, n, value, data:
            events.append(['read', a, n]) if visible(a, n) else None)
        u.hook_add(UC_HOOK_MEM_WRITE, lambda engine, access, a, n, value, data: observe(a, n, value))
        def invalid(engine, access, a, n, value, data):
            nonlocal fault
            fault = ['memory', access, a, n]
            if access in (UC_MEM_WRITE_UNMAPPED, UC_MEM_WRITE_PROT) and writes and writes[-1][1:3] == [a, n]:
                event = writes.pop(); assert events[-1] is event; events.pop()
            return False
        u.hook_add(UC_HOOK_MEM_INVALID, invalid)
        def code(engine, address, size, data):
            if self.kind == 'free' and address == self.free:
                sp = u.reg_read(UC_X86_REG_ESP)
                events.append(['call', '_free', get(sp+4), get(control), get(control+8), get(control+12)])
                for key, offset in (('free_cursor', 0), ('free_capacity', 8), ('free_records', 12)):
                    if key in spec: put(control+offset, spec[key]); observe(control+offset, 4, spec[key])
                u.reg_write(UC_X86_REG_EAX, 0xDEADBEEF); u.reg_write(UC_X86_REG_ECX, 0x22222000)
                u.reg_write(UC_X86_REG_EDX, 0x33333000); u.reg_write(UC_X86_REG_EFLAGS, 0xA47)
                u.reg_write(UC_X86_REG_EIP, get(sp)); u.reg_write(UC_X86_REG_ESP, sp+4)
                return
            start = self.entry if body is None else CANDIDATE
            if not start <= address < start+(self.size if body is None else len(body)):
                raise ValueError(f'Unmodeled execution {address:#x}')
        u.hook_add(UC_HOOK_CODE, code)
        try: u.emu_start(self.entry if body is None else CANDIDATE, STOP, count=25000)
        except UcError:
            if fault is None: raise
        if fault is None:
            assert u.reg_read(UC_X86_REG_EIP) == STOP and u.reg_read(UC_X86_REG_ESP) == STACK+4
            assert [u.reg_read(r) for r in NONVOLATILE] == saved
        assert u.reg_read(UC_X86_REG_FPCW) == cw and u.reg_read(UC_X86_REG_FPTAG) == 0xFFFF
        result = dict(image=sha(u.mem_read(self.base, self.image_size)), arena=sha(u.mem_read(ARENA, ARENA_SIZE)),
            termination=fault or ['return'], events=events)
        if self.kind == 'next' and fault is None: result['return_word'] = u.reg_read(UC_X86_REG_EAX)
        if 'low_word' in spec: result['low_page'] = sha(u.mem_read(0, 4096))
        return result, writes

    def compare(self, variants):
        rows = []
        for label, spec in cases(self.kind):
            original, ordered = self.one(None, spec)
            outcomes = {}
            for name, body in variants.items():
                actual, writes = self.one(body, spec)
                outcomes[name] = dict(final_equal=actual == original, ordered_writes_equal=writes == ordered)
                if actual != original: outcomes[name]['actual'] = actual
            rows.append(dict(case=label, inputs=spec, original=original, comparisons=outcomes))
        return rows
