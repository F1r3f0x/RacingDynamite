"""Compare native surface restoration across the three live record banks."""

import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP

from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 digest, execute, read_word, row, words)
from windows_tracking import load_target

ENTRY, DISPATCH, SLOT = 0x45C730, 0x456C50, 0x50EB9C
PRIMARY, TYPE1, TYPE2 = 0x50E778, 0x50E688, 0x50E7A8
DATA = dict(_g_nativePrimarySurface=PRIMARY, _g_nativeType1Surfaces=TYPE1, _g_nativeType2Surfaces=TYPE2)
RECORDS = (PRIMARY, *(TYPE1 + i * 48 for i in range(5)), *(TYPE2 + i * 48 for i in range(20)))
END = TYPE2 + 20 * 48
ARENA, GUARD = 0x700000, 0x701000
METHODS = ARENA + 0x100
OBJECTS = tuple(ARENA + offset for offset in (0x200, 0x210, 0x220))
IS_LOST, RESTORE = ARENA + 0x20, ARENA + 0x30
LOST = 0x887601C2


class RestoreOracle:
    def __init__(self, root):
        self.target, original = load_target(root)
        pe = pefile.PE(data=original)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(pe.get_data(ENTRY - BASE, 179)) == 'b5fbe03e6aab008cadf961db34a86c9d25525993c52b3a60dbe72a09591d6f71'
        assert digest(pe.get_data(DISPATCH - BASE, 6)) == '9bac4d3e6b644d4ea3199af28c48924cd6366565dfb7bf1f29fe153d81102e31'
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        self.image = pe.get_memory_mapped_image()

    def observe(self, code, active, mode):
        engine = Uc(UC_ARCH_X86, UC_MODE_32)
        engine.mem_map(BASE, self.size)
        engine.mem_write(BASE, self.image)
        engine.mem_map(STACK & ~4095, 4096)
        engine.mem_write(STACK, words(STOP))
        engine.reg_write(UC_X86_REG_ESP, STACK)
        engine.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for register, value in zip(PRESERVED, VALUES):
            engine.reg_write(register, value)
        engine.mem_map(ARENA, 4096)
        if code is not None:
            engine.mem_map(CANDIDATE, 4096)
            engine.mem_write(CANDIDATE, code)
        engine.mem_write(SLOT, words(ENTRY if code is None else CANDIDATE))
        for address in OBJECTS:
            engine.mem_write(address, words(METHODS))
        engine.mem_write(IS_LOST, b'\xC2\x04\x00')
        engine.mem_write(RESTORE, b'\xC2\x04\x00')
        engine.mem_write(METHODS + 0x60, words(IS_LOST))
        engine.mem_write(METHODS + 0x6C, words(RESTORE))
        for index, address in enumerate(RECORDS):
            interface = OBJECTS[(index + 1) % len(OBJECTS)]
            engine.mem_write(address, words(active.get(index, 0), 5, *range(2, 11), interface))
        if mode == 'fault':
            engine.mem_write(RECORDS[25] + 44, words(GUARD))
        events = []
        checked = 0
        lost = mode in ('all-lost', 'reload')

        def service(uc, address, size, data):
            nonlocal checked
            interface = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
            if address == RESTORE:
                events.append(('restore', interface))
                result = 0x80004005
            else:
                events.append(('is-lost', interface))
                checked += 1
                if checked == 1 and mode == 'reload':
                    uc.mem_write(PRIMARY + 44, words(OBJECTS[2]))
                    uc.mem_write(RECORDS[25], words(1))
                    events.append(('redirect', PRIMARY + 44, OBJECTS[2], RECORDS[25]))
                result = LOST if lost else 0x887601C3 if mode == 'other-error' else 0
            uc.reg_write(UC_X86_REG_EAX, result)

        def access(uc, kind, address, width, value, direction):
            if direction == 'read':
                value = read_word(uc, address)
            events.append((direction, address, width, value & 0xFFFFFFFF))

        for address in (IS_LOST, RESTORE):
            engine.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        for hook, direction in ((UC_HOOK_MEM_READ, 'read'), (UC_HOOK_MEM_WRITE, 'write')):
            engine.hook_add(hook, access, direction, begin=TYPE1, end=END - 1)
        faults = execute(engine, DISPATCH)
        result = engine.reg_read(UC_X86_REG_EAX) if not faults else None
        markers = [read_word(engine, address + 4) for address in RECORDS]
        if code is None:
            if mode == 'fault':
                assert len(faults) == 1 and faults[0][1:] == (GUARD, 4)
            else:
                expected = dict(active)
                if mode == 'reload':
                    expected[25] = 1
                    assert ('restore', OBJECTS[2]) in events
                markers_expected = [1 if lost and expected.get(index) == 1 else 5 for index in range(26)]
                assert not faults and markers == markers_expected
                assert result == (0 if 1 in markers_expected else 1)
        return dict(final=dict(result=result, faults=faults, markers=markers,
                               primary_interface=read_word(engine, PRIMARY + 44)), accesses=events)

    def compare(self, bodies):
        cases = [(f'single-{index}', {index: 1}, 'all-lost') for index in range(26)]
        cases += [('none', {}, 'all-lost'), ('all', dict.fromkeys(range(26), 1), 'all-lost'),
                  ('exact-active', {0: 2, 3: -1, 24: 1}, 'all-lost'),
                  ('not-lost', {0: 1, 1: 1, 25: 1}, 'not-lost'),
                  ('other-error', {0: 1, 4: 1, 6: 1}, 'other-error'),
                  ('redirect-and-enable-last', {0: 1, 4: 1}, 'reload'),
                  ('bad-interface', {0: 1, 25: 1}, 'fault')]
        return [row(label, self.observe(None, active, mode),
                    {role: self.observe(code, active, mode) for role, code in bodies.items()})
                for label, active, mode in cases]
