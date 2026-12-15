"""Compare authentic graphics queue, allocation and color conversion behaviors."""
from hashlib import sha256
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ,
                     UC_HOOK_MEM_WRITE, UC_HOOK_MEM_INVALID, UC_PROT_READ)
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP
from port_records import read_rows
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, read_word, row, words
from windows_tracking import load_target

CONTROL, BUCKETS, STREAM, PACKETS = 0x51fc88, 0x51feac, 0x51fce0, 0x51fd18
HEAP, RAW, GROW, PUBLISH = 0x469400, 0x45f4a0, 0x45f560, 0x456d10
MEM, A, B, DUMMY, NODE = 0x760000, 0x760100, 0x761100, 0x762200, 0x763000
SYMBOLS = {
    'Gfx_AllocTrackedBytes': (0x5f4c0, dict(_Gfx_AllocBytes=RAW, _Gfx_GrowPointerTable=GROW, _malloc=HEAP),
                              dict(_g_nativePrimitiveRecordControl=CONTROL)),
    'Gfx_FlushResourceDrawQueue': (0x5f3e0, dict(_Gfx_DrawListDispatch=PUBLISH),
                                   dict(_g_resourceDrawBuckets=BUCKETS, _g_resourceDrawStream=STREAM,
                                        _g_resourceDrawPacketWords=PACKETS)),
    'Gfx_ConvertRgb24To565': (0x63c60, {}, {}),
}


def setup(engine, name, case):
    engine.mem_write(MEM, bytes(range(256)) * 64)
    if name == 'Gfx_AllocTrackedBytes':
        records = case.get('records', A)
        engine.mem_write(CONTROL, words(case.get('index', 1), case.get('previous', 0), case.get('capacity', 4), records))
        if MEM <= records < MEM + 0x4000:
            engine.mem_write(records, words(*case.get('slots', (12, 0, 24, 0, 36))))
        engine.mem_write(B, words(33, 0, 44, 55, 0))
        return (case.get('size', 48),), ((CONTROL, 16), (MEM, 0x4000))
    if name == 'Gfx_ConvertRgb24To565':
        destination = case.get('destination', B)
        source = case.get('source', A)
        if case.get('protected'):
            engine.mem_protect(B & ~4095, 4096, UC_PROT_READ)
        args = (source, case.get('width', 6), case.get('height', 3), case.get('source_pitch', 18),
                destination, case.get('destination_pitch', 16))
        return args, ((MEM, 0x4000),)
    engine.mem_write(DUMMY, words(0, 0))
    engine.mem_write(BUCKETS, words(*([DUMMY] * 1024)))
    engine.mem_write(STREAM, words(*([0xf1f2f3f4] * 14)))
    engine.mem_write(PACKETS, words(*range(80)))
    if not case.get('empty'):
        length = case.get('chain', 3)
        for link in range(length):
            next_link = DUMMY if link >= length - 1 else NODE + 8 * (link + 1)
            engine.mem_write(NODE + 8 * link, words(next_link, 9 + link))
        engine.mem_write(BUCKETS + 1023 * 4, words(NODE))
        engine.mem_write(NODE + 8 * length, words(DUMMY, 6))
        engine.mem_write(BUCKETS + 341 * 4, words(NODE + 8 * length))
    if case.get('fault') == 'head':
        engine.mem_write(BUCKETS + 1023 * 4, words(0))
    elif case.get('fault') == 'packet':
        engine.mem_write(NODE + 4, words(0x400000))
    elif case.get('fault') == 'output':
        engine.mem_protect(STREAM & ~4095, 4096, UC_PROT_READ)
    elif case.get('fault') == 'next':
        engine.mem_write(NODE, words(0x7a0000))
    return (), ((STREAM, BUCKETS - STREAM + 4 * 1024), (MEM, 0x4000))


def observe(image, image_size, name, code, case, calls):
    engine = Uc(UC_ARCH_X86, UC_MODE_32)
    engine.mem_map(BASE, image_size)
    engine.mem_write(BASE, image)
    engine.mem_map(MEM, 0x4000)
    engine.mem_map(STACK & ~4095, 4096)
    engine.reg_write(UC_X86_REG_ESP, STACK)
    engine.reg_write(UC_X86_REG_EFLAGS, 0x202)
    for reg, value in zip(PRESERVED, VALUES):
        engine.reg_write(reg, value)
    args, regions = setup(engine, name, case)
    engine.mem_write(STACK, words(STOP, *args))
    if code:
        engine.mem_map(CANDIDATE, 4096)
        engine.mem_write(CANDIDATE, code)
    trace, faults = [], []
    pending = None
    redirected = False

    def service(uc, address, _length, _data):
        arg = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
        if address == PUBLISH:
            header = struct.unpack('<5I', uc.mem_read(arg, 20))
            coords, data, first_zero, second_zero, coord_x = header
            assert coords == arg + 16 and data == STREAM
            event = ('dispatch', first_zero, second_zero, coord_x)
            value = 902
        else:
            event = ('call', address, arg)
            value = case.get('allocation', 0x57575757) if address == HEAP else 0x61626364
            if case.get('redirect') and address == HEAP:
                uc.mem_write(CONTROL + 12, words(B))
            if case.get('shrink') and address == HEAP:
                uc.mem_write(CONTROL + 8, words(1))
        trace.append(event)
        uc.reg_write(UC_X86_REG_EAX, value)

    def access(uc, _kind, addr, length, value, op):
        nonlocal pending, redirected
        if any(base <= addr < base + extent for base, extent in regions) or STACK+4 <= addr < STACK+4+len(args)*4:
            if op == 'read':
                value = int.from_bytes(uc.mem_read(addr, length), 'little')
            trace.append((op, addr, length, value))
        if case.get('live_index') and not redirected and addr == STREAM and op == 'write':
            pending = NODE + 4, words(18)
            redirected = True
        elif case.get('live_cursor') and not redirected and addr == CONTROL and op == 'read':
            pending = CONTROL, words(5)
            redirected = True

    def apply_pending(uc, _address, _length, _data):
        nonlocal pending
        if pending:
            addr, data = pending
            uc.mem_write(addr, data)
            pending = None

    def invalid(_uc, kind, address, length, _value, _data):
        faults.append((kind, address, length))
        return False

    if 'live_index' in case or 'live_cursor' in case:
        engine.hook_add(UC_HOOK_CODE, apply_pending)
    for address in calls.values():
        engine.mem_write(address, b'\xc3')
        engine.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
    engine.hook_add(UC_HOOK_MEM_READ, access, 'read')
    engine.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
    engine.hook_add(UC_HOOK_MEM_INVALID, invalid)
    try:
        engine.emu_start(CANDIDATE if code else BASE + SYMBOLS[name][0], STOP, count=90000)
    except UcError:
        if not faults:
            raise
    finished = engine.reg_read(UC_X86_REG_EIP) == STOP
    if finished:
        assert engine.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(engine.reg_read(reg) for reg in PRESERVED) == VALUES
    elif not faults:
        raise ValueError('No return or fault')
    return dict(faults=faults, finished=finished,
                result=engine.reg_read(UC_X86_REG_EAX) if finished and name=='Gfx_AllocTrackedBytes' else None,
                state=[sha256(engine.mem_read(addr, length)).hexdigest() for addr, length in regions],
                args=engine.mem_read(STACK+4,len(args)*4).hex()), trace


CASES = {
    'Gfx_AllocTrackedBytes': [{}, {'size': 0}, {'capacity': 1}, {'capacity': -1}, {'index': -1},
        {'slots': (11, 22, 33, 44)}, {'previous': 3}, {'allocation': 0}, {'redirect': True},
        {'shrink': True}, {'records': 0}, {'live_cursor': True}],
    'Gfx_FlushResourceDrawQueue': [{}, {'empty': True}, {'chain': 1}, {'chain': 29}, {'chain': 45},
        {'live_index': True}, *({'fault': kind} for kind in ('head','packet','output','next'))],
    'Gfx_ConvertRgb24To565': [{}, {'height': 0}, {'height': -1}, {'width': 0}, {'width': -3},
        {'destination': A + 1}, {'destination': A - 1}, {'source_pitch': -10, 'destination_pitch': -12},
        {'destination_pitch': 0}, {'source': 0}, {'destination': 0}, {'protected': True},
        {'destination': STACK + 20, 'width': 2, 'height': 1}],
}


class Oracle:
    def __init__(self, root, name):
        self.name = name
        rva, self.targets, self.data_targets = SYMBOLS[name]
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        self.image = pe.get_memory_mapped_image()
        records = {row['rva']: row for row in read_rows(root / 'tracking/baseline.jsonl')}
        original = records[rva]
        assert sha256(pe.get_data(rva, original['ranges'][0]['byte_size'])).hexdigest() == original['original_sha256']
        if name == 'Gfx_FlushResourceDrawQueue':
            coordinator = records[0x5e760]
            code = pe.get_data(0x5e760, coordinator['ranges'][0]['byte_size'])
            assert sha256(code).hexdigest() == coordinator['original_sha256']
            call = 0x5e86f
            opcode, rel = struct.unpack_from('<Bi', code, call - 0x5e760)
            assert opcode == 0xe8 and call + 5 + rel == rva

    def compare(self, bodies):
        def capture(body, case):
            final, accesses = observe(self.image, self.size, self.name, body, case, self.targets)
            return dict(final=final, accesses=accesses)

        return [row(str(case), capture(None, case), {name: capture(body, case) for name, body in bodies.items()})
                for case in CASES[self.name]]
