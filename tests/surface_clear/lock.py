"""Compare DirectDraw lock modes, descriptor reads and caller-visible stores."""

from itertools import product
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP

from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 digest, execute, read_word, row, words)
from windows_tracking import load_target

ENTRY, WRAPPER, SLOT, CLEAR = 0x45C530, 0x456C10, 0x50EB90, 0x45C3D0
LOCK_SITES = (0x45C3EC, 0x45C419, 0x45C487)
ARENA, GUARD = 0x700000, 0x701000
RECORD, VTABLE, PIXELS = (ARENA + offset for offset in (0x100, 0x300, 0x400))
OBJECTS = tuple(ARENA + offset for offset in (0x180, 0x1C0, 0x200))
METHODS = {
    ARENA + 0x40: ('lost', 0x60, 1), ARENA + 0x50: ('lock', 0x64, 5),
    ARENA + 0x60: ('restore', 0x6C, 1), ARENA + 0x70: ('unlock', 0x80, 2),
}
FLAGS = {1: 0x11, 2: 0x01, 3: 0x21}
FAILURE = 0x80004005
STALE = 0xA510B946


class LockOracle:
    def __init__(self, root):
        self.target, original = load_target(root)
        pe = pefile.PE(data=original)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        for entry, size, expected in (
            (ENTRY, 326, '35592a3ed0bfaa7af2ea2a5d0ca5116f8f7f3f225a78705c31cc9ddfa8b3b512'),
            (WRAPPER, 20, '46a5ae6e26d29bf872659b827ff00209cb3cae73e67617b72aa1e49bf4a528d3'),
            (CLEAR, 210, 'dd3bd132e2b814763aab3ab5f58c6b162ddf69bb41a46f98e2cdd5a9b87df8d6'),
        ):
            assert digest(pe.get_data(entry - BASE, size)) == expected
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage

    def observe(self, code, mode, prior, active, locked, scenario, clear, seed):
        engine = Uc(UC_ARCH_X86, UC_MODE_32)
        engine.mem_map(BASE, self.size)
        engine.mem_write(BASE, self.image)
        engine.mem_map(STACK & ~4095, 4096)
        engine.mem_write(STACK - 512, words(seed) * 128)
        args = (RECORD,) if clear else (RECORD, mode)
        engine.mem_write(STACK, words(STOP, *args))
        engine.reg_write(UC_X86_REG_ESP, STACK)
        engine.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for register, value in zip(PRESERVED, VALUES):
            engine.reg_write(register, value)
        engine.mem_map(ARENA, 4096)
        engine.mem_write(ARENA, b'\xD3' * 4096)
        if code is not None:
            engine.mem_map(CANDIDATE, 4096)
            engine.mem_write(CANDIDATE, code)
        engine.mem_write(SLOT, words(ENTRY if code is None else CANDIDATE))
        if clear:
            for address in LOCK_SITES:
                opcode, offset = struct.unpack('<Bi', engine.mem_read(address, 5))
                assert opcode == 0xE8 and address + 5 + offset == ENTRY
                if code is not None:
                    engine.mem_write(address + 1, words(CANDIDATE - address - 5))
        for address in OBJECTS:
            engine.mem_write(address, words(VTABLE))
        for address, (_, slot, count) in METHODS.items():
            engine.mem_write(VTABLE + slot, words(address))
            engine.mem_write(address, b'\xC2' + struct.pack('<H', count * 4))
        engine.mem_write(RECORD, words(active, 7, locked, prior, 0x11101000, PIXELS,
                                      9, 3, 2, 32, 0, GUARD if scenario == 'bad-object' else OBJECTS[0]))
        events = []
        calls = []
        descriptor_words = set()

        def record_access(uc, kind, address, width, value, direction):
            if direction == 'read':
                value = int.from_bytes(uc.mem_read(address, width), 'little')
            events.append((direction, address, width, value & 0xFFFFFFFF))

        def descriptor_read(uc, kind, address, width, value, data):
            if address in descriptor_words:
                events.append(('descriptor-read', address, width,
                               int.from_bytes(uc.mem_read(address, width), 'little')))

        def method(uc, address, size, data):
            name, _, count = METHODS[address]
            stack = uc.reg_read(UC_X86_REG_ESP)
            interface, *values = struct.unpack('<' + 'I' * count, uc.mem_read(stack + 4, count * 4))
            assert interface in OBJECTS
            result = 0
            detail = ()
            if name == 'lost':
                if scenario == 'lost-replace':
                    uc.mem_write(RECORD + 44, words(OBJECTS[1]))
                    result = 0x887601C2
                elif scenario == 'other-lost-status':
                    result = 0x887601C3
            elif name == 'restore':
                if scenario == 'lost-replace':
                    uc.mem_write(RECORD + 44, words(OBJECTS[2]))
                    result = FAILURE
            elif name == 'unlock':
                detail = tuple(values)
                assert values == [RECORD + 44]
                if scenario == 'unlock-false':
                    result = FAILURE
                elif scenario == 'unlock-replace':
                    uc.mem_write(RECORD + 44, words(OBJECTS[1]))
            else:
                rectangle, desc, flags, event = values
                assert read_word(uc, desc) == 108 and rectangle == event == 0
                detail = (flags, desc, digest(uc.mem_read(desc, 108)))
                descriptor_words.update((desc + 16, desc + 36))
                if not scenario.startswith('unwritten'):
                    pixels = 0 if scenario == 'null-pixels' else PIXELS
                    pitch = -37 if scenario == 'negative-pitch' else 9
                    uc.mem_write(desc + 36, words(pixels))
                    uc.mem_write(desc + 16, words(pitch))
                result = {'written-failure': FAILURE, 'unwritten-failure': FAILURE,
                          'positive-lock-status': 1}.get(scenario, 0)
            event = (name, interface, *detail)
            calls.append(event)
            events.append(event)
            uc.reg_write(UC_X86_REG_EAX, result)

        for address in METHODS:
            engine.hook_add(UC_HOOK_CODE, method, begin=address, end=address)
        for opcode, direction in ((UC_HOOK_MEM_READ, 'read'), (UC_HOOK_MEM_WRITE, 'write')):
            engine.hook_add(opcode, record_access, direction, begin=RECORD, end=GUARD - 1)
        if not clear:
            engine.hook_add(UC_HOOK_MEM_READ, descriptor_read, begin=STACK - 512, end=STACK - 1)
        faults = execute(engine, CLEAR if clear else WRAPPER, args)
        returned = engine.reg_read(UC_X86_REG_EAX) if not faults else None
        record = struct.unpack('<12I', engine.mem_read(RECORD, 48))
        if code is None:
            if not clear and any(call[0] == 'lock' for call in calls):
                assert [call[2] for call in calls if call[0] == 'lock'] == [FLAGS[mode]]
            if scenario == 'unwritten-failure':
                writes = [(event[1], event[3]) for event in events if event[0] == 'write']
                pointers = [(address, value) for address, value in writes if address in (RECORD + 16, RECORD + 20)]
                assert pointers == [(RECORD + 16, 0 if mode == 3 else seed),
                                    (RECORD + 20, 0 if mode == 1 else seed), (RECORD + 16, 0), (RECORD + 20, 0)]
                assert returned == 0 and record[2:7] == (0, 0, 0, 0, 9)
            if scenario == 'lost-replace':
                names = ('lost', 'restore', 'lock') if mode in FLAGS else ('lost', 'restore')
                assert [(call[0], call[1]) for call in calls if call[0] != 'unlock'] == list(zip(names, OBJECTS))
                assert record[1] == 1
            if scenario == 'other-lost-status':
                assert [call[0] for call in calls] == ['lost', 'lock'] and record[1] == 7
            if scenario == 'bad-object':
                assert len(faults) == 1 and faults[0][1:] == (GUARD, 4)
        return dict(final=dict(result=returned, faults=faults, record=record, calls=calls,
                               pixels=digest(engine.mem_read(PIXELS, 192))), accesses=events)

    def compare(self, bodies):
        cases = [(*args, 'ordinary', False, STALE)
                 for args in product((0, 1, 2, 3, -1), (0, 1, 2, 3), (0, 1, -1), (0, 1, 2))]
        cases += [(mode, 1, 1, 1, scenario, False, STALE) for mode, scenario in (
            (3, 'unlock-false'), (3, 'unlock-replace'), (0, 'lost-replace'), (2, 'bad-object'),
            (3, 'lost-replace'), (2, 'written-failure'), (3, 'written-failure'),
            (2, 'unwritten-success'), (3, 'unwritten-success'),
        )]
        cases += [(mode, 1, 1, 1, 'unwritten-failure', False, seed)
                  for mode in (2, 3) for seed in (STALE, 0, 0xAC180B24)]
        cases += [(mode, 0, 1, -1, scenario, False, STALE)
                  for mode in FLAGS
                  for scenario in ('unwritten-failure', 'negative-pitch', 'null-pixels',
                                   'positive-lock-status', 'other-lost-status')]
        cases += [(0, prior, 1, bool(prior), 'ordinary', True, STALE) for prior in (0, 1, 2, 3)]
        return [row(':'.join(map(str, args)), self.observe(None, *args),
                    {role: self.observe(body, *args) for role, body in bodies.items()})
                for args in cases]
