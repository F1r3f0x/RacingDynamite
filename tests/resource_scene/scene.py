"""Observe the resource scene coordinator with common modeled child calls."""
from hashlib import sha256
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP
from port_records import read_rows
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, read_word, row, words
from windows_tracking import load_target

ENTRY = 0x45e760
INITIALIZE, CACHED_PALETTE, CUBE, SECONDARY_CONTROL = 0x4bacf0, 0x51ab34, 0x51fe48, 0x520360
ALLOC, BAKE, BUILD, CONFIG, CAMERA_COPY, PRIMITIVE_COPY, INSTANCE, FLUSH, RESET, NOOP = (
    0x45f4a0, 0x463cd0, 0x463b00, 0x456cc0, 0x45f690, 0x45fe30, 0x45e880, 0x45f3e0, 0x45f390, 0x45f020)
CALLS = {
    '_Gfx_AllocBytes': ALLOC, '_Gfx_BakeResourceLightmaps': BAKE, '_Gfx_BuildResourceColorCube': BUILD,
    '_Gfx_ConfigureDispatch': CONFIG, '_Gfx_CopyPrimitiveDescriptor': PRIMITIVE_COPY,
    '_Gfx_CopySecondaryResourceDescriptor': CAMERA_COPY, '_Gfx_DrawResourceInstance': INSTANCE,
    '_Gfx_FlushResourceDrawQueue': FLUSH, '_Gfx_ResetResourceDrawQueue': RESET, '_Gfx_ResourceDrawNoop': NOOP,
}
DATA = {'_g_nativeSecondaryControl': SECONDARY_CONTROL, '_g_resourceBakeColorCube': CUBE,
        '_g_resourceBakeControl': INITIALIZE, '_g_resourceBakePalette': CACHED_PALETTE}
SCRATCH, VIEW, TABLE, ALT, ITEM1, ITEM2 = 0x760000, 0x760100, 0x761100, 0x761200, 0x762100, 0x762200


def observe(image, image_size, code, case):
    uc = Uc(UC_ARCH_X86, UC_MODE_32)
    uc.mem_map(BASE, image_size)
    uc.mem_write(BASE, image)
    uc.mem_map(SCRATCH, 0x4000)
    uc.mem_map(STACK & ~4095, 4096)
    uc.reg_write(UC_X86_REG_ESP, STACK)
    uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
    uc.mem_write(STACK, words(STOP, case.get('camera', 4), 0x763800, 0x763300))
    if code:
        uc.mem_map(CANDIDATE, 4096)
        uc.mem_write(CANDIDATE, code)
    for reg, value in zip(PRESERVED, VALUES):
        uc.reg_write(reg, value)
    uc.mem_write(INITIALIZE, words(case.get('init', 1), case.get('bake', 0)))
    uc.mem_write(SECONDARY_CONTROL, words(0x11111111, 0x22222222, case.get('capacity', 4), TABLE))
    uc.mem_write(TABLE, words(0, case.get('first_record', ITEM1), 0, ITEM2, 0))
    uc.mem_write(ALT, words(0, ITEM2, ITEM1, 0, 0))
    uc.mem_write(VIEW, words(0, 1, 2, 3, 4, 320, 200))
    uc.mem_write(ITEM1, bytes(range(96)))
    uc.mem_write(ITEM2, bytes(range(96, 192)))
    if case.get('real_reset'):
        uc.mem_write(0x51fb68, words(1))
    regions = ((INITIALIZE, 8), (CACHED_PALETTE, 4), (CUBE, 4), (SECONDARY_CONTROL, 16), (SCRATCH, 0x4000))
    trace, faults = [], []
    configured = []
    primitive_local = None

    def service(engine, address, _size, _data):
        nonlocal primitive_local
        sp = engine.reg_read(UC_X86_REG_ESP)
        a, b, c, d, e = [read_word(engine, sp + i * 4) for i in range(1, 6)]
        ret = 0xa1231234
        if address == ALLOC:
            trace.append(('allocate', a, read_word(engine, CACHED_PALETTE)))
            ret = case.get('alloc', 0x763c00)
            if case.get('after_alloc'):
                engine.mem_write(INITIALIZE, words(*case['after_alloc']))
            if case.get('camera_alias'):
                engine.mem_write(STACK + 4, words(case['camera_alias']))
        elif address == BUILD:
            trace.append(('color-cube', a, b))
            if case.get('cube_rewire'):
                engine.mem_write(CACHED_PALETTE, words(VIEW))
                engine.mem_write(CUBE, words(ITEM1))
        elif address == CAMERA_COPY:
            trace.append(('copy-camera', b))
            engine.mem_write(a, words(*range(9), case.get('primitive', 5), 98))
        elif address == PRIMITIVE_COPY:
            trace.append(('copy-primitive', b))
            primitive_local = a
            engine.mem_write(a, words(*range(14), case.get('view', VIEW)))
            if 'after_primitive' in case:
                engine.mem_write(INITIALIZE, words(*case['after_primitive']))
        elif address == BAKE:
            trace.append(('bake', bytes(engine.mem_read(a,44)).hex()))
            if case.get('bake_rewire'):
                engine.mem_write(primitive_local + 56, words(0x7a0000))
                engine.mem_write(VIEW + 20, words(111, 71))
        elif address == CONFIG:
            configured.append((a, b, c, d, e))
            trace.append(('configure', *configured[-1]))
            if case.get('pixels_alias'):
                engine.mem_write(STACK + 8, words(case['pixels_alias']))
        elif address == INSTANCE:
            trace.append(('draw', bytes(engine.mem_read(sp + 4, 140)).hex(), read_word(engine, sp + 144)))
            if case.get('draw_rewire'):
                engine.mem_write(SECONDARY_CONTROL + 8, words(4, ALT))
        else:
            trace.append(('call', address))
        engine.reg_write(UC_X86_REG_EAX, ret)
        engine.reg_write(UC_X86_REG_ECX, 0x11224455)
        engine.reg_write(UC_X86_REG_EDX, 0x66778899)

    def access(engine, _kind, address, size, value, op):
        if any(base <= address < base + extent for base, extent in regions) or STACK + 4 <= address < STACK + 16:
            if op == 'read':
                value = int.from_bytes(engine.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

    def fault(_engine, kind, address, size, _value, _data):
        faults.append((kind, address, size))
        return False

    for endpoint in CALLS.values():
        if endpoint == RESET and case.get('real_reset'):
            # Keep the authenticated helper, including its shared backing writes.
            continue
        uc.mem_write(endpoint, b'\xc3')
        uc.hook_add(UC_HOOK_CODE, service, begin=endpoint, end=endpoint)
    uc.hook_add(UC_HOOK_MEM_READ, access, 'read')
    uc.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
    uc.hook_add(UC_HOOK_MEM_INVALID, fault)
    try:
        uc.emu_start(CANDIDATE if code else ENTRY, STOP, count=20000)
    except UcError:
        if not faults:
            raise
    returned = uc.reg_read(UC_X86_REG_EIP) == STOP
    if returned:
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
    elif not faults:
        raise ValueError('Non-returning scene case')
    return dict(faults=faults, returned=returned, configured=configured,
                regions=[sha256(uc.mem_read(addr,extent)).hexdigest() for addr,extent in regions]), trace


CASES = [{}, {'init':0}, {'init':2,'bake':1}, {'bake':1}, {'bake':1,'alloc':0}, {'bake':1,'cube_rewire':True},
         {'after_alloc':(0,1)}, {'init':0,'after_primitive':(1,0)}, {'bake':1,'bake_rewire':True},
         {'capacity':0}, {'capacity':1}, {'capacity':-1}, {'draw_rewire':True}, {'pixels_alias':0x763004},
         {'camera_alias':12}, {'view':0x7a0000}, {'first_record':0x7a0000},
         {'init':0,'capacity':1,'real_reset':True}]


class Oracle:
    targets = CALLS
    data_targets = DATA

    def __init__(self, root):
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        self.image = pe.get_memory_mapped_image()
        records = {row['rva']: row for row in read_rows(root / 'tracking/baseline.jsonl')}
        for address in (ENTRY, RESET):
            rva = address - BASE
            record = records[rva]
            assert sha256(pe.get_data(rva, record['ranges'][0]['byte_size'])).hexdigest() == record['original_sha256']

    def compare(self, bodies):
        def capture(body, case):
            final, accesses = observe(self.image, self.size, body, case)
            return dict(final=final, accesses=accesses)

        return [row(str(case), capture(None, case), {name: capture(body, case) for name, body in bodies.items()})
                for case in CASES]
