"""Observe mutable name lists, prefix matches and shared record publication."""

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_INVALID,
                     UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_MEM_FETCH_UNMAPPED, UC_PROT_READ)
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, read_word, row, words
from windows_tracking import load_target

ENTRY, SIZE, SHA = 0x460860, 646, '1eb84b4cc5448f726e623b47e611860499a6f47b763d7148d91fc22f74035e4d'
CONTROL, NAMED = 0x51fe98, 0x5203b8
ALLOC, FREE, GROW, COPY, REGISTER, RELEASE = 0x45f4a0, 0x45f8b0, 0x45f560, 0x460cf0, 0x460de0, 0x4611b0
AREA, END, PRIMITIVE, ALT_PRIMITIVE, NAMES, ALT_NAMES, FIRST, SECOND, QUERY, OLD, OUTPUT, NAME0, NAME1 = (
    0x760000, 0x764000, 0x760100, 0x760200, 0x760300, 0x760400, 0x760500, 0x760600, 0x761000,
    0x761c00, 0x762000, 0x762a00, 0x762b00)
TARGETS = dict(_Gfx_AllocBytes=ALLOC, _Gfx_FreeBytes=FREE, _Gfx_GrowPointerTable=GROW,
               _Gfx_CopyNamedPrimitiveDescriptor=COPY, _Gfx_NamedPrimitiveOpNative=REGISTER,
               _Gfx_FreeNamedPrimitiveDescriptor=RELEASE)
DATA = dict(_g_nativePrimitiveControl=CONTROL,_g_nativeNamedControl=NAMED)


class Oracle:
    targets = TARGETS
    data_targets = DATA

    def __init__(self, root):
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(pe.get_data(ENTRY - BASE, SIZE)) == SHA
        self.image = pe.get_memory_mapped_image()
        self.image_size = pe.OPTIONAL_HEADER.SizeOfImage

    def capture(self, code, case):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.image_size)
        e.mem_write(BASE, self.image)
        e.mem_map(AREA, END - AREA)
        e.mem_write(AREA, bytes(range(256)) * 64)
        e.mem_map(STACK & ~4095, 4096)
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        query = case.get('query', b'ab.b\0')
        qptr = case.get('input', QUERY) if query is not None else 0
        args = (qptr, case.get('id', 2))
        e.mem_write(STACK, words(STOP, *args))
        if code is not None:
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, code)
        e.mem_write(CONTROL, words(case.get('cursor', 2), 0x70001234, case.get('capacity', 6), PRIMITIVE))
        e.mem_write(NAMED, words(1, 0x20123456, case.get('named_capacity', 4), NAMES))
        e.mem_write(PRIMITIVE, words(OLD, 0, OLD, 0, OLD, 0))
        e.mem_write(ALT_PRIMITIVE, words(0, OLD, 0, OLD, OLD, 0))
        e.mem_write(NAMES, words(*case.get('named_slots', (0, FIRST, SECOND, 0))))
        e.mem_write(ALT_NAMES, words(0, SECOND, FIRST, 0))
        e.mem_write(FIRST, words(case.get('name0', NAME0), case.get('counter', 18)))
        e.mem_write(SECOND, words(case.get('name1', NAME1), 29))
        e.mem_write(NAME0, case.get('stored0', b'a\0'))
        e.mem_write(NAME1, case.get('stored1', b'b\0'))
        if AREA <= qptr < END:
            e.mem_write(qptr, query[:END-qptr])
        if case.get('protected_input'):
            e.mem_protect(QUERY & ~4095, 4096, UC_PROT_READ)

        trace, faults, registrations = [], [], []
        pending = None

        def service(uc, pc, _width, _data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b = [read_word(uc, sp + 4 * i) for i in (1, 2)]
            result = 0x7777cccc
            if pc == ALLOC:
                event = ('allocate', a)
                result = case.get('allocation', OUTPUT)
                if case.get('alloc_redirect'):
                    uc.mem_write(CONTROL + 12, words(ALT_PRIMITIVE))
            elif pc == FREE:
                event = ('free', a)
                if case.get('free_redirect'):
                    uc.mem_write(CONTROL + 12, words(ALT_PRIMITIVE))
            elif pc == GROW:
                event = ('grow', a)
                uc.mem_write(CONTROL, words(3, 0x70001234, 8, ALT_PRIMITIVE))
            elif pc == COPY:
                event = ('copy-default', b)
                uc.mem_write(a, words(NAME0, 12, 0) + bytes(65))
            elif pc == REGISTER:
                name = read_word(uc, a)
                suffix = bytearray()
                while (ch := uc.mem_read(name + len(suffix), 1)[0]):
                    suffix.append(ch)
                    assert len(suffix) < 700
                uses = read_word(uc, a + 4)
                event = ('register', suffix.hex(), uses, b)
                registrations.append(event)
                result = case.get('returned_id', 3)
            else:
                assert pc == RELEASE
                event = ('release', read_word(uc, a), read_word(uc, a + 4))
            trace.append(event)
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x5313c649)
            uc.reg_write(UC_X86_REG_EDX, 0x6c45987c)

        def access(uc, _kind, address, width, value, op):
            nonlocal pending
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, width), 'little')
            trace.append((op, address, width, value & ((1 << (width * 8)) - 1)))
            if case.get('reroute') and address == NAME0 + 1 and op == 'read':
                pending = NAMED + 12, words(ALT_NAMES)
            if case.get('shrink') and address == SECOND + 4 and op == 'write':
                pending = NAMED + 8, words(2)

        def apply(uc, _pc, _width, _data):
            nonlocal pending
            if pending:
                uc.mem_write(*pending)
                pending = None

        def fault(_uc, kind, address, width, _value, _data):
            faults.append((kind, address, width))
            return False

        if case.get('reroute') or case.get('shrink'):
            e.hook_add(UC_HOOK_CODE, apply)
        for address in TARGETS.values():
            e.mem_write(address, b'\xc3')
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        regions = ((AREA, END - AREA), (CONTROL, 16), (NAMED, 16))
        for start, extent in regions:
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=start + extent - 1)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=start + extent - 1)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(CANDIDATE if code is not None else ENTRY, STOP, count=200000)
        except UcError:
            if not faults:
                raise
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP
            assert e.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES
        if case.get('boundary') and code is None:
            assert faults == [(UC_MEM_FETCH_UNMAPPED, 1, 1)]
            assert e.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert read_word(e, PRIMITIVE + 8) == OUTPUT
            assert e.mem_read(OUTPUT, 408) == words(*([1]*101), 0)
        return dict(final=dict(faults=faults, registered=registrations,
                               return_value=None if faults else e.reg_read(UC_X86_REG_EAX),
                               returned=e.reg_read(UC_X86_REG_EIP) == STOP,
                               return_stack_delta=e.reg_read(UC_X86_REG_ESP) - STACK if case.get('boundary') else None,
                               state=[digest(e.mem_read(start, size)) for start,size in regions]),
                    accesses=trace)

    def compare(self, bodies):
        cases = [{}, {'query': None}, {'query': None, 'id': 0, 'free_redirect': True},
                 {'query': None, 'id': 5}, {'query': None, 'id': -1}, {'id': -1}, {'id': 6},
                 {'id': 0}, {'id': 0, 'cursor': 6}, {'id': 0, 'cursor': 4}, {'query': b'.\0'},
                 {'query': b'\0'}, {'query': b'c.d\0'}, {'query': b'a.b.\0'},
                 {'query': b'ab\0', 'stored0': b'\0'}, {'query': b'c.d\0', 'returned_id': 0},
                 {'named_capacity': 0}, {'named_capacity': -1}, {'name0': 0},
                 {'reroute': True}, {'shrink': True}, {'counter': -1}, {'alloc_redirect': True},
                 {'free_redirect': True}, {'allocation': 0}, {'protected_input': True, 'query': b'c.a\0'},
                 {'input': END - 4, 'query': b'abcd'}, {'name0': 0x7a0000}, {'input': 0x7a0000},
                 {'query': b'.'.join([b'ab']*100)+b'\0'},
                 {'query': b'.'.join([b'ab']*101)+b'\0', 'boundary': True}]
        return [row(str(case), self.capture(None, case), {name: self.capture(body, case) for name, body in bodies.items()})
                for case in cases]
