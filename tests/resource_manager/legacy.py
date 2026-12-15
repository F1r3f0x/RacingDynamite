"""Observe legacy named record selection and lifetime against the Windows image."""

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_INVALID,
                     UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, read_word, row, words
from windows_tracking import load_target

LEGACY, SIZE, SHA = 0x460f90, 539, '3b4153830d297745e0c123de5ef4249589bd58964d8be9d4993497a033167a75'
CONTROL = 0x5203b8
ALLOC, FREE, GROW, STRING, PARAMETERS, NAMED = 0x45f4a0, 0x45f8b0, 0x45f560, 0x460480, 0x460d70, 0x460de0
AREA, END, SLOTS, ALT, INPUT, FIRST, SECOND, NEW, QUERY, OLD_NAME, OLD_PARAMS, TEXT = (
    0x760000, 0x763000, 0x760100, 0x760200, 0x760300, 0x760400, 0x760500, 0x760600,
    0x761000, 0x761200, 0x761400, 0x761600)
TARGETS = dict(_Gfx_AllocBytes=ALLOC, _Gfx_FreeBytes=FREE, _Gfx_GrowPointerTable=GROW,
               _Gfx_CopyAllocatedString=STRING, _Gfx_CopyPrimitiveParameters=PARAMETERS,
               _Gfx_NamedPrimitiveOpNative=NAMED)
DATA = dict(_g_nativeNamedControl=CONTROL)


class Oracle:
    targets = TARGETS
    data_targets = DATA

    def __init__(self, root):
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(pe.get_data(LEGACY - BASE, SIZE)) == SHA
        self.image = pe.get_memory_mapped_image()
        self.image_size = pe.OPTIONAL_HEADER.SizeOfImage

    def capture(self, code, case):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.image_size)
        e.mem_write(BASE, self.image)
        e.mem_map(AREA, END - AREA)
        e.mem_write(AREA, b'\xaf' * (END - AREA))
        e.mem_map(STACK & ~4095, 4096)
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        args = (case.get('input', INPUT), case.get('id', 0))
        e.mem_write(STACK, words(STOP, *args))
        if code is not None:
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, code)

        def record(address, name, params):
            e.mem_write(address, words(name) + bytes(range(29)) +
                        words(params, 0x89012345, 0x78563412) + bytes(range(32)))

        record(INPUT, case.get('name', QUERY), case.get('parameters', OLD_PARAMS + 32))
        record(FIRST, case.get('first_name', OLD_NAME), OLD_PARAMS)
        record(SECOND, TEXT, OLD_PARAMS + 16)
        e.mem_write(QUERY, case.get('query', b'query\0'))
        e.mem_write(OLD_NAME, case.get('stored', b'stored\0'))
        e.mem_write(TEXT, b'other\0')
        e.mem_write(SLOTS-4, words(SECOND, *case.get('slots', (0, FIRST, 0, SECOND, 0, 0))))
        e.mem_write(ALT, words(0, SECOND, NEW, 0, 0, 0))
        e.mem_write(CONTROL, words(case.get('cursor', 2), 0x11112222, case.get('capacity', 5),
                                   case.get('table', SLOTS)))
        trace, faults = [], []
        pending = None

        def service(uc, pc, _width, _data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b = [read_word(uc, sp + 4 * i) for i in (1, 2)]
            result = 0xabba1234
            if pc == ALLOC:
                event = ('allocate', a)
                result = case.get('allocation', NEW)
                if case.get('redirect_alloc'):
                    uc.mem_write(CONTROL + 12, words(ALT))
            elif pc == FREE:
                event = ('free', a)
                if case.get('redirect_free') and a == OLD_PARAMS:
                    uc.mem_write(CONTROL + 12, words(ALT))
                if case.get('replace_name') and a == OLD_NAME:
                    uc.mem_write(FIRST + 33, words(OLD_PARAMS + 12))
            elif pc == GROW:
                event = ('grow', a)
                uc.mem_write(CONTROL + 8, words(1000, ALT))
            elif pc == NAMED:
                event = ('delegate', a, b)
                result = 69
            elif pc == STRING:
                event = ('clone-string', a, b)
                uc.mem_write(b, words(TEXT + 24 if a else 0))
            else:
                assert pc == PARAMETERS
                event = ('clone-params', a, b)
                uc.mem_write(b, words(OLD_PARAMS + 96 if a else 0))
            trace.append(event)
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x64539c89)
            uc.reg_write(UC_X86_REG_EDX, 0x987fab54)

        def access(uc, _kind, address, width, value, op):
            nonlocal pending
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, width), 'little')
            trace.append((op, address, width, value & ((1 << (width * 8)) - 1)))
            if case.get('repoint_name') and address == QUERY and op == 'read':
                pending = (FIRST, words(TEXT))

        def apply(uc, _pc, _width, _data):
            nonlocal pending
            if pending:
                uc.mem_write(*pending)
                pending = None

        def fault(_uc, kind, address, width, _value, _data):
            faults.append((kind, address, width))
            return False

        if case.get('repoint_name'):
            e.hook_add(UC_HOOK_CODE, apply)
        for address in TARGETS.values():
            e.mem_write(address, b'\xc3')
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        regions = ((AREA, END - AREA), (CONTROL, 16))
        for start, extent in regions:
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=start + extent - 1)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=start + extent - 1)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(CANDIDATE if code is not None else LEGACY, STOP, count=100000)
        except UcError:
            if not faults:
                raise
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP
            assert e.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES
        return dict(final=dict(faults=faults,
                               return_value=None if faults else e.reg_read(UC_X86_REG_EAX),
                               state=[digest(e.mem_read(start, size)) for start,size in regions]),
                    accesses=trace)

    def compare(self, bodies):
        cases = [{}, {'input': 0, 'id': 1}, {'input': 0, 'id': -1}, {'input': 0, 'id': -4, 'capacity': -5},
                 {'input': 0, 'id': 0, 'slots': (FIRST, SECOND, 0, 0)}, {'input': 0, 'id': 3, 'capacity': 1},
                 {'input': 0, 'id': 2}, {'input': 0, 'id': 1, 'redirect_free': True},
                 {'input': 0, 'id': 1, 'replace_name': True}, {'input': 0, 'id': 1,'table': 0},
                 {'id': -1}, {'id': 5}, {'id': 4}, {'id': 3}, {'cursor':5}, {'name': 0},
                 {'query': b'\0'}, {'query': b'Q' * 128}, {'query': b'stored\0'}, {'stored': b'\0'},
                 {'first_name': 0}, {'slots': (FIRST, SECOND, 0, 0)}, {'slots': (0, 0, 0, 0, 0)},
                 {'first_name': 0x7a0000}, {'name': 0x7a0000}, {'id': 1, 'input': FIRST},
                 {'id': 1, 'input': FIRST + 4}, {'id': 2, 'allocation': 0}, {'id': 2, 'redirect_alloc': True},
                 {'input': END - 16,'id': 2}, {'repoint_name': True}]
        return [row(str(case), self.capture(None, case), {name: self.capture(body, case) for name, body in bodies.items()})
                for case in cases]
