"""Compare the five Color candidates with the authenticated original bodies."""
from collections import Counter
from hashlib import sha256
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile
from port_records import encode, read_rows
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, read_word, row, words
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_INTR,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP)
from windows_tracking import load_target

FUNCTIONS = {
    'Color_BuildBlendTable': 0x2450,
    'Color_BuildShadingTableExact': 0x2320,
    'Color_BuildShadingTableBanded': 0x23B0,
    'Color_ComputeScanlineSteps': 0x22B0,
    'Color_StepPalette': 0x46480,
}
INIT, CLASSIFY, NEAREST, FAST, AVERAGE, INTERPOLATE = 0x402260, 0x4024E0, 0x4028A0, 0x4026C0, 0x402810, 0x402850
SERVICES = dict(
    _Color_InitTableOfSquares=INIT, _Color_ClassifyPaletteBands=CLASSIFY,
    _Color_FindNearestColor=NEAREST, _Color_FindNearestColorBanded=FAST,
    _Color_AverageRGBPair=AVERAGE, _Color_InterpolateRGB=INTERPOLATE,
)
COLOR_ARGS = {
    'Color_BuildBlendTable': (INIT, CLASSIFY, NEAREST, INTERPOLATE),
    'Color_BuildShadingTableExact': (INIT, NEAREST, AVERAGE),
    'Color_BuildShadingTableBanded': (INIT, CLASSIFY, FAST, AVERAGE),
}
AREA, FIRST, SECOND, PAL, OUT, OTHER, INVALID = 0x760000, 0x760100, 0x761100, 0x762200, 0x764000, 0x765000, 0x7A0000


def signed(value):
    return struct.unpack('<i', words(value))[0]


def div(value, denominator):
    negative = (value < 0) != (denominator < 0)
    quotient = abs(value) // abs(denominator)
    return -quotient if negative else quotient


def recipe(name, spec):
    return {
        'Color_BuildBlendTable': lambda: (PAL, spec.get('out', OUT), spec.get('alpha', 128)),
        'Color_BuildShadingTableExact': lambda: (FIRST, spec.get('n', 3), SECOND, spec.get('m', 4), spec.get('out', OUT), PAL, 0x1234ABCD),
        'Color_BuildShadingTableBanded': lambda: (FIRST, spec.get('n', 3), SECOND, spec.get('m', 4), spec.get('out', OUT), PAL, 0x1234ABCD),
        'Color_ComputeScanlineSteps': lambda: (181, -92, spec['divisor']),
        'Color_StepPalette': lambda: (FIRST, spec.get('target', SECOND), spec.get('out', OUT), spec.get('amount', 5)),
    }[name]()


CASES = {
    'Color_BuildBlendTable': [{'alpha': 128}, {'alpha': -257}, {'alpha': 0x80000000},
                              {'alpha': 17, 'out': OUT + 0xff00}, {'alpha': 64, 'mutate': 'blend-alpha'},
                              {'alpha': 64, 'mutate': 'blend-slots'}],
    'Color_BuildShadingTableExact': [{}, {'m': 0xAB010004}, {'m': -1}, {'m': 65536}, {'n': -1}, {'n': 0},
                                    {'m': 0x10001, 'out': FIRST + 1}, {'mutate': 'shade-search'}, {'mutate': 'shade-row'},
                                    {'out': OUT + 0x10000}, {'mutate': 'shade-class'}],
    'Color_BuildShadingTableBanded': [{}, {'m': 0xFFFE0004}, {'m': -1}, {'m': 65536}, {'n': -1}, {'n': 0},
                                     {'m': 0x10001, 'out': FIRST + 1}, {'mutate': 'shade-search'}, {'mutate': 'shade-row'},
                                     {'out': OUT + 0x10000}, {'mutate': 'shade-class'}],
    'Color_ComputeScanlineSteps': [{'divisor': d} for d in (1, 2, 127, 1280, 2559, 65535, 65536, 65537, 0,
                                                         -1, -255, -65535, -65536, -65537,
                                                         0x7FFFFFFF, 0x80000000, 0x87654321)],
    'Color_StepPalette': [{'amount': a} for a in (0, 1, 5, 255, 256, 300, -1, -257, 0x7FFFFFFF, 0x80000000)]
                         +[{'out': FIRST + 1}, {'out': SECOND - 1}, {'out': STACK + 16}, {'out': STACK + 4}, {'out': STACK + 12}, {'mutate': 'step-amount', 'amount': -1},
                           {'target': INVALID}, {'out': OUT + 0x10000}],
}


class ColorOracle:
    def __init__(self, root, name):
        self.name = name
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        rva = FUNCTIONS[name]
        self.entry = BASE + rva
        record, = (r for r in read_rows(root / 'tracking/baseline.jsonl') if r['rva'] == rva)
        self.extent = record['ranges'][0]['byte_size']
        assert sha256(pe.get_data(rva, self.extent)).hexdigest() == record['original_sha256']
        targets = COLOR_ARGS.get(name, ())
        self.targets = {n: a for n, a in SERVICES.items() if a in targets}

    def observe(self, code, spec):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.size)
        e.mem_write(BASE, self.image)
        e.mem_map(AREA, 0x14000)
        e.mem_map(STACK & ~4095, 4096)
        e.mem_write(AREA, (bytes(((i * 17 + 13) & 255 for i in range(256))) * 0x140))
        args = recipe(self.name, spec)
        e.mem_write(STACK, words(STOP, *args))
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        if code is not None:
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, code)
        trace = []
        calls = Counter()
        faults = []
        memory = sha256()
        sequence = sha256()
        changed = pending = False
        cycle = None
        visits = {}

        def event(*data):
            if self.name == 'Color_BuildBlendTable':
                sequence.update((encode(data) + '\n').encode())
            else:
                trace.append(data)

        def service(uc, address, size, data):
            calls[address] += 1
            rank = calls[address]
            count = {INIT: 0, CLASSIFY: 1, NEAREST: 3, FAST: 3, AVERAGE: 3, INTERPOLATE: 4}[address]
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b, c, alpha = ([read_word(uc, sp + 4 + 4 * i) for i in range(count)] + [None] * 4)[:4]
            result = 0xABCDEF01
            if address in (AVERAGE, INTERPOLATE):
                left, right = uc.mem_read(a, 3), uc.mem_read(b, 3)
                if address == AVERAGE:
                    value = [(x + y) // 2 for x, y in zip(left, right)]
                else:
                    value = [div(signed(x * (256 - alpha) + y * alpha), 256) for x, y in zip(left, right)]
                uc.mem_write(c, words(*value))
                args_out = (a, b, 'rgb', alpha)
            elif address in (NEAREST, FAST):
                rgb = struct.unpack('<3i', uc.mem_read(a, 12))
                result = sum(n * v for n, v in enumerate(rgb, 1)) & 255
                args_out = (rgb, b, c)
                if rank == 1 and spec.get('mutate') == 'shade-row':
                    uc.mem_write(STACK + 8, words(1))
                    uc.mem_write(STACK + 20, words(OTHER))
                    uc.mem_write(STACK + 4, words(FIRST + 6))
                if rank == 1 and spec.get('mutate') == 'blend-alpha':
                    uc.mem_write(STACK + 12, words(222))
                if rank == 1 and spec.get('mutate') == 'blend-slots':
                    uc.mem_write(STACK + 4, words(PAL + 3))
                    uc.mem_write(STACK + 8, words(OUT + 16))
            else:
                args_out = (a,)
                if address == CLASSIFY and spec.get('mutate') == 'shade-class':
                    uc.mem_write(STACK + 16, words(2))
                    uc.mem_write(STACK + 24, words(PAL + 9))
            if rank == 1 and address == AVERAGE and spec.get('mutate') == 'shade-search':
                uc.mem_write(STACK + 24, words(PAL + 9))
                uc.mem_write(STACK + 28, words(0x5555BEEF))
            event('call', address, *args_out, result)
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x91827364)
            uc.reg_write(UC_X86_REG_EDX, 0xFAB68754)

        def access(uc, kind, addr, size, value, op):
            nonlocal pending, changed
            if AREA <= addr < AREA + 0x14000 or STACK + 4 <= addr < STACK + 4 + 4 * len(args):
                if op == 'read':
                    value = int.from_bytes(uc.mem_read(addr, size), 'little')
                if self.name == 'Color_BuildBlendTable' and AREA <= addr < AREA + 0x14000:
                    memory.update(struct.pack('<IIII', addr, size, value, op == 'write'))
                else:
                    event(op, addr, size, value)
            if spec.get('mutate') == 'step-amount' and addr == STACK + 16 and op == 'read' and not changed:
                pending = True
                changed = True

        def detect_cycle(uc, addr, size, data):
            nonlocal cycle
            if cycle is not None:
                return
            regs = tuple(uc.reg_read(reg) for reg in (*PRESERVED, UC_X86_REG_EAX, UC_X86_REG_ECX,
                                                      UC_X86_REG_EDX, UC_X86_REG_ESP, UC_X86_REG_EFLAGS))
            state = (regs, bytes(uc.mem_read(STACK - 32, 48)))
            if state in visits:
                cycle = len(trace) - visits[state]
                uc.emu_stop()
            else:
                visits[state] = len(trace)

        def step(uc, addr, size, data):
            nonlocal pending
            if pending:
                uc.mem_write(STACK + 16, words(127))
                pending = False

        def fault(uc, kind, addr, size, value, data):
            faults.append(('memory', kind, addr, size))
            return False

        def interrupt(uc, vector, data):
            faults.append(('processor', vector))
            uc.emu_stop()

        for address in self.targets.values():
            e.mem_write(address, b'\xc3')
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        if spec.get('mutate') == 'step-amount':
            e.hook_add(UC_HOOK_CODE, step)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        e.hook_add(UC_HOOK_INTR, interrupt)
        start = CANDIDATE if code is not None else self.entry
        if self.name == 'Color_ComputeScanlineSteps':
            body = code if code is not None else self.image[self.entry - BASE:self.entry - BASE + self.extent]
            loop, = (i for i in Cs(CS_ARCH_X86, CS_MODE_32).disasm(body, start)
                   if i.mnemonic == 'jmp' and int(i.op_str, 16) < i.address)
            e.hook_add(UC_HOOK_CODE, detect_cycle, begin=loop.address, end=loop.address)
        try:
            e.emu_start(start, STOP, count=8000000 if self.name != 'Color_ComputeScanlineSteps' else 20000)
        except UcError:
            if not faults:
                raise
        finished = e.reg_read(UC_X86_REG_EIP) == STOP
        if not (finished or faults or cycle):
            raise ValueError(f'{self.name} exhausted the instruction budget in {spec}')
        if finished:
            assert e.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert tuple(e.reg_read(reg) for reg in PRESERVED) == VALUES
        returned = e.reg_read(UC_X86_REG_EAX) if finished and self.name == 'Color_ComputeScanlineSteps' else None
        if self.name == 'Color_ComputeScanlineSteps' and cycle is not None:
            trace = trace[-cycle:]
        if self.name == 'Color_BuildBlendTable':
            trace.extend([('ordered', sequence.hexdigest()), ('data', memory.hexdigest())])
        return dict(final=dict(faults=faults, result=returned, finished=finished, cycle=cycle,
                               arguments=e.mem_read(STACK + 4, 4 * len(args)).hex(),
                               calls=dict(calls), memory=sha256(e.mem_read(AREA, 0x14000)).hexdigest()),
                    accesses=trace)

    def compare(self, bodies):
        return [row(str(case), self.observe(None, case),
                    {name: self.observe(body, case) for name, body in bodies.items()})
                for case in CASES[self.name]]
