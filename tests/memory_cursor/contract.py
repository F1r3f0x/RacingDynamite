"""Differential 32-bit allocation and fixed-point cursor contracts."""
import hashlib
import random
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_INTR,
                     UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_INVALID)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_EDI,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP)

from windows_tracking import load_target

ARENA, STACK, STOP, CANDIDATE = 0x700000, 0x8fe800, 0x900000, 0x790000
PRESERVED = (UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP)
SAVED = (0x11223344, 0x55667788, 0x99aabbcc, 0xddeeff00)
MASK = 0xffffffff
ALLOC_BYTES, MALLOC = 0x45f4a0, 0x469400
RVA_ALIGNED, RVA_CURSOR = 0x61840, 0x65d90
PACKING, PACKING_CALL = 0x617e0, 0x6180f
TEMPLATE, HEAD = 0x51fc00, 0x51fe40
SCHEDULER, SCHEDULER_CALL = 0x67180, 0x671f4
DIVISOR, MAX_VOICES = 0x5203e8, 0x5203f4
HELPERS = {'__allshl': 0x791000, '__aulldiv': 0x792000}
DATA = bytes((i * 137 + 64) & 255 for i in range(4096))


def digest(data):
    return hashlib.sha256(data).hexdigest()


def words(*values):
    return struct.pack('<' + 'I' * len(values), *(v & MASK for v in values))


def unpack_word(data):
    return struct.unpack('<I', data)[0]


def map_code(e, address, code):
    e.mem_map(address & ~4095, 4096)
    e.mem_write(address, code)


def machine(arguments):
    e = Uc(UC_ARCH_X86, UC_MODE_32)
    e.mem_map(STACK & ~4095, 4096)
    params = words(STOP, *arguments)
    e.mem_write(STACK, params)
    e.reg_write(UC_X86_REG_ESP, STACK)
    e.reg_write(UC_X86_REG_EFLAGS, 0x202)
    for reg, value in zip(PRESERVED, SAVED):
        e.reg_write(reg, value)
    return e, params


def execute(e, entry, params, size):
    events, faults = [], []

    def record_access(_, access, address, width, value, op):
        if ARENA <= address < ARENA + size:
            stored = value & ((1 << (8 * width)) - 1) if op == 'write' else None
            events.append((op, address - ARENA, width, stored))

    def bad_access(_, code, address, width, value, data):
        faults.append(('memory', code, address, width))
        return False

    def trap(engine, number, _):
        faults.append(('trap', number))
        engine.emu_stop()

    e.hook_add(UC_HOOK_MEM_READ, record_access, 'read')
    e.hook_add(UC_HOOK_MEM_WRITE, record_access, 'write')
    e.hook_add(UC_HOOK_MEM_INVALID, bad_access)
    e.hook_add(UC_HOOK_INTR, trap)
    try:
        e.emu_start(entry, STOP, count=100000)
    except UcError:
        if not faults:
            raise
    value = None
    if not faults:
        assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert e.mem_read(STACK, len(params)) == params
        assert tuple(e.reg_read(reg) for reg in PRESERVED) == SAVED
        assert e.reg_read(UC_X86_REG_EFLAGS) & 0x400 == 0
        value = e.reg_read(UC_X86_REG_EAX)
    return dict(final=dict(eax=value, memory_sha256=digest(e.mem_read(ARENA, size)), faults=faults),
                ordered=dict(accesses=events))


def case(label, inputs, original, variants):
    comparisons = {name: dict(final_equal=outcome['final'] == original['final'],
                              ordered_writes_equal=outcome['ordered'] == original['ordered'], **outcome)
                   for name, outcome in variants.items()}
    return dict(case=label, inputs=inputs, original=original, comparisons=comparisons)


class OriginalCaller:
    def __init__(self, root, rva, extent, code_hash, caller, call, caller_extent, caller_hash):
        self.target, binary = load_target(root)
        pe = pefile.PE(data=binary)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.image_size = pe.OPTIONAL_HEADER.SizeOfImage
        self.image = pe.get_memory_mapped_image()
        self.entry = self.base + rva
        self.original = pe.get_data(rva, extent)
        self.caller = self.base + caller
        self.call = self.base + call
        assert digest(self.original) == code_hash
        assert digest(pe.get_data(caller, caller_extent)) == caller_hash
        opcode, displacement = struct.unpack('<Bi', pe.get_data(call, 5))
        assert opcode == 0xe8 and self.call + 5 + displacement == self.entry

    def redirected(self, args, code):
        e, params = machine(args)
        e.mem_map(self.base, self.image_size)
        e.mem_write(self.base, self.image)
        if code is not None:
            e.mem_write(self.call + 1, words(CANDIDATE - self.call - 5))
            map_code(e, CANDIDATE, code)
        return e, params


class AlignedOracle(OriginalCaller):
    def __init__(self, root):
        super().__init__(root, RVA_ALIGNED, 47,
            '02150c922745d67bfe77182db1c615fb172490b6f730092ffb3e6c460b3f3b34',
            PACKING, PACKING_CALL, 85,
            '3e028a97ebd2430f4181d83bd55f460261c9506827cddcee83adce2ea65650b9')
        offset = ALLOC_BYTES - self.base
        self.allocate = self.image[offset:offset + 21]
        assert digest(self.allocate) == '2a7819df61b5e4eddd3b8f22a5a85e18f39ff17301f5ab6db1733e69913da9f6'

    def allocation(self, code, entry, size, alignment, raw):
        e, params = machine((size, alignment))
        map_code(e, entry, code)
        map_code(e, ALLOC_BYTES, self.allocate)
        map_code(e, MALLOC, b'\xc3')
        e.mem_map(ARENA, 0x20000)
        e.mem_write(ARENA, b'\xa5' * 0x20000)
        calls = []

        def malloc(engine, address, width, data):
            requested = unpack_word(engine.mem_read(engine.reg_read(UC_X86_REG_ESP) + 4, 4))
            calls.append(requested)
            engine.reg_write(UC_X86_REG_EAX, raw)

        e.hook_add(UC_HOOK_CODE, malloc, begin=MALLOC, end=MALLOC)
        result = execute(e, entry, params, 0x20000)
        result['ordered']['malloc'] = calls
        return result

    def packing(self, code, head, node, pixels):
        e, params = self.redirected((), code)
        e.mem_write(MALLOC, b'\xc3')
        e.mem_map(ARENA, 0x40000)
        e.mem_write(ARENA, b'\xa5' * 0x40000)
        template = (0x11223, 0x44556, 0, 0, 0, 0x121212)
        e.mem_write(TEMPLATE, words(*template))
        e.mem_write(HEAD, words(head))
        malloc, publication = [], []

        def service(engine, address, width, data):
            requested = unpack_word(engine.mem_read(engine.reg_read(UC_X86_REG_ESP) + 4, 4))
            index = len(malloc)
            assert index in (0, 1) and requested == (24, 0x20004)[index]
            prefix = bytes(engine.mem_read(node, 24)) if index == 1 else b''
            malloc.append((requested, prefix.hex()))
            engine.reg_write(UC_X86_REG_EAX, (node, pixels)[index])

        def publish(_, access, address, width, value, data):
            publication.append((address, width, value))

        e.hook_add(UC_HOOK_CODE, service, begin=MALLOC, end=MALLOC)
        e.hook_add(UC_HOOK_MEM_WRITE, publish, begin=HEAD, end=HEAD)
        result = execute(e, self.caller, params, 0x40000)
        result['ordered'].update(malloc=malloc, publication=publication)
        result['final']['head'] = unpack_word(e.mem_read(HEAD, 4))
        if node and len(malloc) == 2:
            assert malloc[1][1] == words(*template[:-1], head).hex()
        return result

    def compare(self, variants):
        specs = [(size, alignment, ARENA + offset) for size in (0, 1, 24, 0xfffffff1)
                 for alignment in (1, 3, 16, 256, 65536) for offset in (0, 1, 0xfc)]
        specs += [(12, 0, ARENA + 10), (0xfffffff8, 4, ARENA + 16), (24, 65536, 0),
                  (1, 3, 0xfffffff8), (10, 65536, ARENA + 0x10007)]
        rows = []
        for size, align, raw in specs:
            inputs = (size, align, raw)
            original = self.allocation(self.original, self.entry, *inputs)
            request = (size + align + 4) & MASK
            assert original['ordered']['malloc'] == ([request] if request else [])
            if not original['final']['faults']:
                expected = ((raw + 4) & MASK)
                expected = (expected + align - expected % align) & MASK
                assert original['final']['eax'] == expected
                assert original['ordered']['accesses'] == [('write', expected - 4 - ARENA, 4, raw)]
            elif align == 0:
                assert original['final']['faults'] == [('trap', 0)]
                assert not original['ordered']['accesses']
            results = {name: self.allocation(code, CANDIDATE, *inputs) for name, code in variants.items()}
            rows.append(case(f'allocation-{size:x}-{align:x}-{raw:x}', inputs, original, results))

        for label, args in [('first-page', (0, ARENA + 0x100, ARENA + 0x10020)),
                            ('second-page', (ARENA + 0x200, ARENA + 0x100, ARENA + 0x10020)),
                            ('failed-node', (ARENA + 0x200, 0, ARENA + 0x10020)),
                            ('failed-pixels', (ARENA + 0x200, ARENA + 0x100, 0))]:
            head, node, pixels = args
            original = self.packing(None, *args)
            calls = original['ordered']['malloc']
            assert [request for request, prefix in calls] == ([24, 0x20004] if node else [24])
            if node and pixels:
                assert original['final']['eax'] == (head or ARENA + 0x20000)
                assert original['ordered']['publication'] == [(HEAD, 4, node)]
            else:
                assert original['final']['faults'] and not original['ordered']['publication']
                assert original['final']['head'] == head
            results = {name: self.packing(code, *args) for name, code in variants.items()}
            rows.append(case(label, args, original, results))
        return rows


class CursorOracle(OriginalCaller):
    def __init__(self, root, runtime):
        super().__init__(root, RVA_CURSOR, 43,
            '148777878078db119c8471eb17f57a3abf2b5b41550bb82934d9bdd7267caa5a',
            SCHEDULER, SCHEDULER_CALL, 189,
            '87a2693cb4d54096f38794849085a9aee6568f8eab73e34e727a609a2e8f286b')
        self.helpers = {name: code for name, (_, code) in runtime.items()}
        assert self.helpers.keys() == HELPERS.keys()

    def cursor(self, code, entry, frequency, integer, fraction, divisor):
        e, params = machine((frequency, integer, fraction, divisor))
        map_code(e, entry, code)
        if entry == CANDIDATE:
            for name, helper in self.helpers.items():
                map_code(e, HELPERS[name], helper)
        e.mem_map(ARENA, 4096)
        e.mem_write(ARENA, DATA)
        return execute(e, entry, params, 4096)

    def scheduler(self, code):
        e, params = self.redirected((ARENA,), code)
        if code is not None:
            for name, helper in self.helpers.items():
                map_code(e, HELPERS[name], helper)
        e.mem_map(ARENA, 4096)
        e.mem_write(DIVISOR, words(3))
        e.mem_write(MAX_VOICES, words(0))
        e.mem_write(ARENA + 0x300, words(0, 256))
        e.mem_write(ARENA + 0x400, words(0, 250))
        e.mem_write(ARENA + 0x500, words(0, 100, 10, 30))
        e.mem_write(ARENA, words(ARENA + 0x300, 10, 0xc0000000, 0, 1, 0, 0, 0, ARENA + 36))
        e.mem_write(ARENA + 36, words(ARENA + 0x400, 3, 0, 0, 3, 0, 0, 0, ARENA + 72))
        e.mem_write(ARENA + 72, words(ARENA + 0x500, 47, 0, 0, 1, 2, 0, 0, 0))
        result = execute(e, self.caller, params, 4096)
        result['final']['voices'] = [
            [unpack_word(e.mem_read(ARENA + i * 36 + j * 4, 4)) for j in (1, 2, 4, 5)]
            for i in range(3)]
        return result

    def compare(self, variants):
        rng = random.Random(RVA_CURSOR)
        vectors = [(frequency, divisor) for frequency in (0, 1, 3, 0x800000, 0x1000000, 0xffffffff)
                   for divisor in (1, 3, 1000, 0x80000001, 0xffffffff)]
        vectors += [(rng.getrandbits(32), rng.getrandbits(32) or 1) for _ in range(24)]
        specs = [(frequency, ARENA + 80 + delta, ARENA + 80, divisor)
                 for frequency, divisor in vectors for delta in (-4, -1, 0, 1, 4)]
        specs += [(1, ARENA + 84, ARENA + 80, 0),
                  (1, ARENA + 4096, ARENA + 80, 3), (1, ARENA + 84, ARENA + 4096, 3),
                  (1, ARENA + 4094, ARENA + 80, 3), (1, ARENA + 84, ARENA + 4094, 3)]
        rows = []
        for index, args in enumerate(specs):
            frequency, integer, fraction, divisor = args
            original = self.cursor(self.original, self.entry, *args)
            if not original['final']['faults']:
                integer_step, remainder = divmod((frequency << 8) & MASK, divisor)
                fraction_step = ((remainder << 32) // divisor) & ~15
                expected = bytearray(DATA)
                new_fraction = struct.unpack_from('<I', expected, fraction - ARENA)[0] + fraction_step
                struct.pack_into('<I', expected, fraction - ARENA, new_fraction & MASK)
                old_integer = struct.unpack_from('<I', expected, integer - ARENA)[0]
                struct.pack_into('<I', expected, integer - ARENA,
                                 (old_integer + integer_step + (new_fraction > MASK)) & MASK)
                assert original['final']['memory_sha256'] == digest(expected)
                assert original['final']['eax'] == fraction_step
            elif divisor == 0:
                assert original['final']['faults'] == [('trap', 0)]
                assert not original['ordered']['accesses']
            results = {name: self.cursor(code, CANDIDATE, *args) for name, code in variants.items()}
            rows.append(case(f'cursor-{index}', args, original, results))

        original = self.scheduler(None)
        assert original['final']['voices'] == [
            [96, 0x15555550, 1, 0], [259, 0, 0, 0], [72, 0x55555550, 1, 0]]
        rows.append(case('virtual-voice-scheduler', (), original,
                         {name: self.scheduler(code) for name, code in variants.items()}))
        return rows
