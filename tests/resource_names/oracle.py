"""Observe original name formatting, selection and secondary slot lifetimes."""
from hashlib import sha256

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ,
                     UC_HOOK_MEM_WRITE, UC_HOOK_MEM_INVALID, UC_PROT_READ)
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP
from port_records import read_rows
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, read_word, row, words
from windows_tracking import load_target

PRIMITIVE, NAMED, SECONDARY = 0x51fe98, 0x5203b8, 0x520360
DEFAULT, COPY, ALLOC, FREE = 0x460cb0, 0x460cf0, 0x45f4a0, 0x45f8b0
AREA, OUT, LIST, SLOTS, ALT, ENTRY, TEXT, NEXT, LAST, HEAP = (
    0x760000, 0x760100, 0x760400, 0x760800, 0x760900, 0x760a00, 0x761000, 0x761500, 0x761a00, 0x763000)
FUNCTIONS = {
    'Gfx_ClearSecondarySlotNative': (0x5f950, {'_Gfx_AllocBytes': ALLOC, '_Gfx_FreeBytes': FREE},
                                     {'_g_nativeSecondaryControl': SECONDARY}),
    'Gfx_CopyNamedPrimitiveByStem': (0x60be0, {'_Gfx_CopyNamedPrimitiveDefault': DEFAULT,
                                               '_Gfx_CopyNamedPrimitiveDescriptor': COPY},
                                     {'_g_nativeNamedControl': NAMED}),
    'Gfx_FormatPrimitiveNameList': (0x607d0, {}, {'_g_nativePrimitiveControl': PRIMITIVE, '_g_nativeNamedControl': NAMED}),
}


def initialize(engine, name, case):
    engine.mem_write(AREA, b'\xc5' * 0x5000)
    if name == 'Gfx_ClearSecondarySlotNative':
        engine.mem_write(SECONDARY, words(0xacabad00, case.get('cursor', 1),
                                         case.get('capacity', 4), case.get('records', SLOTS)))
        engine.mem_write(SLOTS, words(*case.get('slots', [HEAP, HEAP + 4, 0, HEAP + 12, 0])))
        engine.mem_write(ALT, words(HEAP + 48, HEAP + 52, HEAP + 56, 0, 0))
        return (case.get('scan', 1),), ((SECONDARY, 16), (AREA, 0x5000))
    engine.mem_write(NAMED, words(0, 0, case.get('capacity', 4), SLOTS))
    engine.mem_write(SLOTS, words(ENTRY, ENTRY + 0x60, ENTRY + 0xc0, ENTRY + 0x120))
    names = case.get('names', (b'A\0', b'BXXX\0', b'ZZQQQ\0', b'A\0'))
    for i, (ptr, value) in enumerate(zip((TEXT, NEXT, LAST, LAST + 0x400), names)):
        engine.mem_write(ptr, value)
        engine.mem_write(ENTRY + 0x60 * i, words(ptr))
    if name == 'Gfx_CopyNamedPrimitiveByStem':
        query = case.get('query', b'A.bmp\0')
        input_ptr = case.get('input_ptr', OUT + 0x100)
        if query is None:
            input_ptr = 0
        elif AREA <= input_ptr <= AREA + 0x4f00:
            engine.mem_write(input_ptr, query)
        if case.get('null_slot'):
            engine.mem_write(SLOTS + 4, words(0))
        return (OUT, input_ptr), ((NAMED, 16), (AREA, 0x5000))
    engine.mem_write(PRIMITIVE, words(0, 0, 8, case.get('primitive_records', ALT)))
    engine.mem_write(ALT, words(0, case.get('list_ptr', LIST)))
    engine.mem_write(LIST, words(*case.get('list', (0, 1, 2, 0))))
    if case.get('protect_output'):
        engine.mem_protect(OUT & ~4095, 4096, UC_PROT_READ)
    return (case.get('output', OUT), case.get('id', 1)), ((PRIMITIVE, 16), (NAMED, 16), (AREA, 0x5000))


def observe(image, image_size, function, code, case, targets):
    u = Uc(UC_ARCH_X86, UC_MODE_32)
    u.mem_map(BASE, image_size)
    u.mem_write(BASE, image)
    u.mem_map(AREA, 0x5000)
    u.mem_map(STACK & ~4095, 4096)
    u.reg_write(UC_X86_REG_ESP, STACK)
    u.reg_write(UC_X86_REG_EFLAGS, 0x202)
    for reg, value in zip(PRESERVED, VALUES):
        u.reg_write(reg, value)
    args, regions = initialize(u, function, case)
    u.mem_write(STACK, words(STOP, *args))
    u.mem_write(STACK - 4, words(case.get('gate', 0xf1a4bc08)))
    if code:
        u.mem_map(CANDIDATE, 4096)
        u.mem_write(CANDIDATE, code)
    trace, faults = [], []
    pending = None
    redirected = False

    def service(e, address, _length, _data):
        sp = e.reg_read(UC_X86_REG_ESP)
        a, b = [read_word(e, sp + 4 * i) for i in (1, 2)]
        result = 0xadab0101
        if address in (DEFAULT, COPY):
            event = ('copy', address, a, b if address == COPY else None)
            e.mem_write(a, words(42 if address == DEFAULT else b))
            if address == COPY and b == 0 and case.get('shorten'):
                e.mem_write(NAMED + 8, words(1))
        elif address == ALLOC:
            event = ('alloc', a)
            result = case.get('allocation', HEAP)
            if 'live_cap' in case:
                e.mem_write(SECONDARY + 8, words(case['live_cap']))
        else:
            event = ('free', a)
            if case.get('reroute'):
                e.mem_write(SECONDARY + 12, words(ALT))
        trace.append(event)
        e.reg_write(UC_X86_REG_EAX, result)
        e.reg_write(UC_X86_REG_ECX, 0x419ce249)
        e.reg_write(UC_X86_REG_EDX, 0x0ef4c4c4)

    def access(e, _kind, address, size, value, op):
        nonlocal pending, redirected
        watches_gate = function == 'Gfx_FormatPrimitiveNameList' and address == STACK - 4
        if watches_gate or any(base <= address < base + length for base, length in regions):
            if op == 'read':
                value = int.from_bytes(e.mem_read(address, size), 'little')
            trace.append((op, address, size, value))
        if case.get('flip_gate') and not redirected and address == ALT + 4 and op == 'read':
            pending = STACK - 4, words(0)
            redirected = True
        if case.get('flip_name') and not redirected and address == NEXT and op == 'read':
            pending = ENTRY + 0x60, words(LAST)
            redirected = True

    def apply(e, _address, _size, _data):
        nonlocal pending
        if pending:
            address, data = pending
            e.mem_write(address, data)
            pending = None

    def invalid(_e, kind, address, size, _value, _data):
        faults.append((kind, address, size))
        return False

    if case.get('flip_gate') or case.get('flip_name'):
        u.hook_add(UC_HOOK_CODE, apply)
    for service_addr in targets.values():
        u.mem_write(service_addr, b'\xc3')
        u.hook_add(UC_HOOK_CODE, service, begin=service_addr, end=service_addr)
    u.hook_add(UC_HOOK_MEM_READ, access, 'read')
    u.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
    u.hook_add(UC_HOOK_MEM_INVALID, invalid)
    try:
        u.emu_start(CANDIDATE if code else BASE + FUNCTIONS[function][0], STOP, count=95000)
    except UcError:
        if not faults:
            raise
    finished = u.reg_read(UC_X86_REG_EIP) == STOP
    if finished:
        assert u.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(u.reg_read(reg) for reg in PRESERVED) == VALUES
    elif not faults:
        raise ValueError('Unexpected nonreturn')
    return dict(faults=faults, finished=finished,
                state=[sha256(u.mem_read(address, size)).hexdigest() for address,size in regions]), trace


CASES = {
    'Gfx_ClearSecondarySlotNative': [{}, {'scan': 0}, {'cursor': 0}, {'capacity': 2},
        {'capacity': 4, 'slots': [1,2,3,4]}, {'capacity': 2, 'live_cap': 3},
        {'capacity': 2, 'live_cap': -1}, {'capacity': 2, 'allocation': 0}, {'reroute': True},
        {'cursor': 7}, {'records': 0}, {'cursor': -1}],
    'Gfx_CopyNamedPrimitiveByStem': [{}, {'query': None}, {'query': b'.bmp\0'}, {'query': b'\0'},
        {'query': b'Z.png\0'}, {'query': b'BXXX\0'}, {'capacity': -1}, {'null_slot': True},
        {'shorten': True}, {'input_ptr': OUT}, {'input_ptr': 0x7a0000}, {'flip_name': True,'query':b'BXXX\0'},
        {'query': b'X' * 260 + b'.aaa\0', 'names': (b'X' * 256 + b'\0',b'X\0',b'C\0',b'A\0')}],
    'Gfx_FormatPrimitiveNameList': [{}, {'gate': 0}, {'id': 0}, {'id': -1}, {'id': 7}, {'id': 8},
        {'gate': 1}, {'list_ptr': 0}, {'list_ptr': 0,'gate':0}, {'protect_output':True},
        {'names': (b'A'*256+b'\0',b'BXXX\0',b'ZZQQQ\0',b'A\0')}, {'output':LIST},
        {'output':TEXT+1}, {'flip_gate':True}, {'primitive_records': 0, 'gate': 0}],
}


class Oracle:
    def __init__(self, root, function):
        self.function = function
        rva, self.targets, self.data_targets = FUNCTIONS[function]
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        self.image_size = pe.OPTIONAL_HEADER.SizeOfImage
        original, = [r for r in read_rows(root / 'tracking/baseline.jsonl') if r['rva'] == rva]
        observed = pe.get_data(rva, original['ranges'][0]['byte_size'])
        assert sha256(observed).hexdigest() == original['original_sha256']

    def compare(self, bodies):
        def capture(body, case):
            final, accesses = observe(self.image, self.image_size, self.function, body, case, self.targets)
            return dict(final=final, accesses=accesses)

        return [row(str(case), capture(None, case), {name: capture(body, case) for name, body in bodies.items()})
                for case in CASES[self.function]]
