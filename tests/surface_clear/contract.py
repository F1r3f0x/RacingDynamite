"""Compare the DirectDraw clear path and ordered record and pixel accesses."""

import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP

from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 digest, execute, read_word, row, words)
from windows_tracking import load_target

ENTRY, DISPATCH, SLOT = 0x45C3D0, 0x456BB0, 0x50EB84
TARGETS = {'_Gfx_SurfaceLockNative': 0x45C530, '_Gfx_SurfaceUnlockNative': 0x45C680}
ARENA = 0x700000
RECORD, OBJECT, VTABLE, PIXELS = (ARENA + offset for offset in (0x100, 0x200, 0x300, 0x500))
GUARD = 0x701000
METHODS = {ARENA + 0x40: ('lost', 0x60, 1), ARENA + 0x50: ('lock', 0x64, 5),
           ARENA + 0x60: ('restore', 0x6C, 1), ARENA + 0x70: ('unlock', 0x80, 2)}


class ClearOracle:
    def __init__(self, root):
        self.target, original = load_target(root)
        pe = pefile.PE(data=original)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        authenticated = (
            (ENTRY, 210, 'dd3bd132e2b814763aab3ab5f58c6b162ddf69bb41a46f98e2cdd5a9b87df8d6'),
            (DISPATCH, 15, '652dfcd5dbaf40c20c1d2f5745962ddee365aa37d367a97cba92f986ba2e2685'),
        )
        for address, size, expected in authenticated:
            assert digest(pe.get_data(address - BASE, size)) == expected
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        self.image = pe.get_memory_mapped_image()

    def observe(self, code, mode, width, height, pitch, scenario):
        engine = Uc(UC_ARCH_X86, UC_MODE_32)
        engine.mem_map(BASE, self.size)
        engine.mem_write(BASE, self.image)
        engine.mem_map(STACK & ~4095, 4096)
        engine.mem_write(STACK, words(STOP, RECORD))
        engine.reg_write(UC_X86_REG_ESP, STACK)
        engine.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for register, value in zip(PRESERVED, VALUES):
            engine.reg_write(register, value)
        engine.mem_map(ARENA, 4096)
        engine.mem_write(ARENA, b'\xA5' * 4096)
        if code is not None:
            engine.mem_map(CANDIDATE, 4096)
            engine.mem_write(CANDIDATE, code)
        engine.mem_write(SLOT, words(ENTRY if code is None else CANDIDATE))
        pixel_pointer = {'alias-pitch': RECORD + 24, 'alias-pixels': RECORD + 20,
                         'alias-mode': RECORD + 12, 'fault': GUARD - 4}.get(scenario, PIXELS)
        engine.mem_write(RECORD, words(0 if scenario == 'inactive' else -1, 0, mode != 0, mode,
                                       0, pixel_pointer, pitch, width, height, 8, 0, OBJECT))
        engine.mem_write(OBJECT, words(VTABLE))
        for address, (_, slot, count) in METHODS.items():
            engine.mem_write(VTABLE + slot, words(address))
            engine.mem_write(address, b'\xC2' + struct.pack('<H', count * 4))
        events = []
        lock_count = unlock_count = 0

        def service(uc, address, size, data):
            nonlocal lock_count, unlock_count
            name, _, count = METHODS[address]
            stack = uc.reg_read(UC_X86_REG_ESP)
            args = struct.unpack('<' + 'I' * count, uc.mem_read(stack + 4, count * 4))
            assert args[0] == OBJECT
            result = 0
            if name == 'lock':
                lock_count += 1
                _, area, descriptor, flags, event = args
                assert not area and not event and read_word(uc, descriptor) == 108
                uc.mem_write(descriptor + 36, words(pixel_pointer))
                uc.mem_write(descriptor + 16, words(pitch))
                events.append((name, flags))
                if scenario == 'fail-lock' or (scenario == 'fail-relock' and lock_count == 2):
                    result = 0x80004005
            elif name == 'unlock':
                unlock_count += 1
                assert args[1] == RECORD + 44
                events.append((name,))
                if scenario == 'fail-unlock' or (scenario == 'fail-final-unlock' and unlock_count == 2):
                    result = 0x80004005
            else:
                events.append((name,))
                if name == 'lost' and scenario == 'lost':
                    result = 0x887601C2
            uc.reg_write(UC_X86_REG_EAX, result)

        def access(uc, kind, address, width, value, direction):
            if direction == 'read':
                value = int.from_bytes(uc.mem_read(address, width), 'little')
            events.append((direction, address, width, value & ((1 << (width * 8)) - 1)))

        for address in METHODS:
            engine.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        for hook, direction in ((UC_HOOK_MEM_READ, 'read'), (UC_HOOK_MEM_WRITE, 'write')):
            engine.hook_add(hook, access, direction, begin=RECORD, end=GUARD - 1)
        faults = execute(engine, DISPATCH, (RECORD,))
        result = engine.reg_read(UC_X86_REG_EAX) if not faults else None
        arena = bytes(engine.mem_read(RECORD, GUARD - RECORD))
        if code is None:
            if scenario == 'fault':
                assert len(faults) == 1 and faults[0][1:] == (GUARD, 4)
            elif scenario == 'inactive' or scenario.startswith('fail'):
                assert not faults and result == 0
            else:
                assert not faults and result == 1
            if scenario == 'ordinary' and width > 0 and height > 0 and pitch >= width:
                expected = bytearray(b'\xA5' * 192)
                for y in range(height):
                    for x in range(width):
                        pixel = (y * pitch + x) * 4
                        expected[pixel:pixel + 4] = bytes(4)
                assert engine.mem_read(PIXELS, len(expected)) == expected
        return dict(final=dict(result=result, faults=faults, memory=digest(arena)),
                    accesses=events)

    def compare(self, bodies):
        cases = [(mode, width, height, pitch, 'ordinary')
                 for mode in (0, 1, 2, 3, 4, -1)
                 for width, height, pitch in ((3, 2, 9), (0, 3, 9), (1, -1, 0), (-1, 2, 9),
                                              (2, 3, -7), (2, 2, 0))]
        cases += [(3, 3, 2, 9, 'inactive'), (0, 2, 1, 9, 'lost'), (0, 2, 1, 9, 'fail-lock'),
                  (1, 2, 1, 9, 'fail-unlock'), (1, 2, 1, 9, 'fail-relock'),
                  (1, 2, 1, 9, 'fail-final-unlock'), (3, 3, 2, 9, 'alias-pitch'),
                  (3, 2, 1, 9, 'alias-pixels'), (3, 1, 1, 9, 'alias-mode'), (3, 2, 1, 9, 'fault')]
        return [row(':'.join(map(str, args)), self.observe(None, *args),
                    {role: self.observe(code, *args) for role, code in bodies.items()})
                for args in cases]
