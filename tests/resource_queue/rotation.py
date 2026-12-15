"""Compare fixed-angle samples and ordered matrix outputs."""
from itertools import product
from math import sin, tau
from random import Random
import struct

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_READ
from unicorn.x86_const import UC_X86_REG_FP7, UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG

from table_init.contract import CANDIDATE, OriginalImage, digest, execute, row, words

ROTATION, INSTANCE, CALL = 0x45eb40, 0x45e880, 0x45e967
ROTATION_SHA = '4f9deafe7275a0f34ed39e8838eb5e069f58f0e4ae185f801dfa0d84b9a88820'
INSTANCE_SHA = 'b65ccdddf912cd0018f1102477f0faf60c5b64c3f0634b9b54f9e47b18b16384'
SINE, SCALE = 0x51bb60, 0x47aef0
AREA, OUT, END = 0x760000, 0x760100, 0x761000
SINE_ARITHMETIC = words(*(int(sin(tau * i / 4096) * 0x7fffffff) for i in range(4096)))
rng = Random(ROTATION)
SINE_STRESS = words(*(rng.getrandbits(32) for _ in range(4096)))
PHASE1 = (0x23456789, 0xabcdef22, 0xffffffff, 0x76543210, 0x33333333, 0x92345678)
PHASE2 = (0x80000000, 0x40000000, 0x20000000, 0xc00f0000, 0xfff7ffff, 0x001fffff)
DATA = dict(_g_nativeSineTable=SINE, _g_resourceRotationScale=SCALE)


class Oracle(OriginalImage):
    targets = {}
    data_targets = DATA

    def __init__(self, root):
        super().__init__(root, ROTATION, 849, ROTATION_SHA, INSTANCE, CALL, 412, INSTANCE_SHA)
        assert self.image[SCALE - 0x400000:SCALE - 0x400000 + 8] == struct.pack('<d', 2**-31)

    def capture(self, code, case):
        output = case.get('output', OUT)
        phases = case.get('phases', PHASE1)
        args = (output, *phases)
        e = self.mapped(args, code)
        e.mem_map(AREA, END - AREA)
        e.mem_write(AREA, b'\x8e' * (END - AREA))
        samples = SINE_STRESS if case.get('stress') else SINE_ARITHMETIC
        e.mem_write(SINE, samples)
        if case.get('readonly'):
            e.mem_protect(AREA, END - AREA, UC_PROT_READ)
        control = case.get('cw', 0x37f)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        if case.get('incoming'):
            e.reg_write(UC_X86_REG_FPSW, 7 << 11)
            e.reg_write(UC_X86_REG_FPTAG, 0x3fff)
            e.reg_write(UC_X86_REG_FP7, (0x8300000000000000, 0x3fff))
        trace = []
        def access(uc, _kind, address, width, value, op):
            value = int.from_bytes(uc.mem_read(address, width), 'little') if op == 'read' else value & 0xffffffff
            trace.append((op, address, width, value))

        for start, end in ((AREA, END - 1), (SINE, SINE + len(samples) - 1), (SCALE, SCALE + 7)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)
        faults = execute(e, ROTATION if code is None else CANDIDATE, args)
        assert e.reg_read(UC_X86_REG_FPCW) == control
        return dict(final=dict(faults=faults, area=digest(e.mem_read(AREA, END - AREA)),
                               sine=digest(e.mem_read(SINE, len(samples))),
                               scale=e.mem_read(SCALE, 36).hex(),
                               depth=e.reg_read(UC_X86_REG_FPSW) & 0x3800 if not faults else None,
                               exceptions=e.reg_read(UC_X86_REG_FPSW) & 0x3f if not faults else None,
                               incoming=e.reg_read(UC_X86_REG_FP7) if case.get('incoming') else None),
                    accesses=trace)

    def compare(self, bodies):
        cases = [{}, {'phases': (0,) * 6}, {'phases': PHASE2}, {'incoming': True},
                 {'output': SINE}, {'output': SINE + 4 * 1024, 'phases': (0,) * 6},
                 {'output': SCALE}, {'output': 0}, {'output': END - 12}, {'readonly': True}]
        phases = [PHASE1, PHASE2]
        random_phases = Random(0x3eb40)
        phases += [tuple(random_phases.getrandbits(32) for _ in range(6)) for _ in range(16)]
        cases += [dict(phases=phase, stress=stress, cw=0x7f | precision | round_mode)
                  for phase, stress, precision, round_mode in product(
                      phases, (False, True), (0, 0x200, 0x300), (0, 0x400, 0x800, 0xc00))]
        return [row(str(case), self.capture(None, case), {name: self.capture(body, case) for name, body in bodies.items()})
                for case in cases]
