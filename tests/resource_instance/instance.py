"""Check the by-value resource draw boundary with the original rotation leaves."""
from hashlib import sha256
from itertools import product
from math import sin, tau
from random import Random
import struct

import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (
    UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP, UC_X86_REG_FPCW,
    UC_X86_REG_FPSW, UC_X86_REG_FPTAG, UC_X86_REG_FP7,
)

from port_records import read_rows
from table_init.contract import BASE, CANDIDATE, OriginalImage, execute, read_word, row, words
from windows_tracking import load_target

INSTANCE, SCENE, CALL = 0x45e880, 0x45e760, 0x45e858
ROTATE, COMBINE, COPY, FREE, PROJECT, QUEUE = (
    0x45ea20, 0x45eb40, 0x45fe30, 0x460000, 0x45eea0, 0x45f030)
BODY_SHA = {
    INSTANCE: 'b65ccdddf912cd0018f1102477f0faf60c5b64c3f0634b9b54f9e47b18b16384',
    SCENE: '67588d85be8188f743cf2441b0edc4539534cc51f37af14f48c30ec61542f2f0',
    ROTATE: 'dae44d9ba58d442b56294df363155843846d55b4a5755b37a9e9c11994fb654d',
    COMBINE: '4f9deafe7275a0f34ed39e8838eb5e069f58f0e4ae185f801dfa0d84b9a88820',
}
CURSOR, POINTS, MESH, LENS = 5374920, 0x760100, 0x760200, 0x760300
CALLS = {
    '_Gfx_BuildResourceRotation': ROTATE, '_Gfx_BuildCombinedResourceRotation': COMBINE,
    '_Gfx_CopyPrimitiveDescriptor': COPY, '_Gfx_FreePrimitiveOwnedFields': FREE,
    '_Gfx_ProjectResourceVertices': PROJECT, '_Gfx_QueueProjectedResourceTriangles': QUEUE,
}
DATA = {'_g_resourceDrawNodeCursor': CURSOR}

SINE = 0x51bb60
SINE_SAMPLE = words(*(int(sin(tau * i / 4096) * 0x7fffffff) for i in range(4096)))


class Oracle(OriginalImage):
    targets = CALLS
    data_targets = DATA

    def __init__(self, root):
        records = {r['rva']: r for r in read_rows(root / 'tracking/baseline.jsonl')}
        draw, scene = (records[address - BASE] for address in (INSTANCE, SCENE))
        super().__init__(root, INSTANCE, draw['ranges'][0]['byte_size'], BODY_SHA[INSTANCE],
                         SCENE, CALL, scene['ranges'][0]['byte_size'], BODY_SHA[SCENE])
        _, raw = load_target(root)
        pe = pefile.PE(data=raw)
        for address in (ROTATE, COMBINE):
            r = records[address - BASE]
            assert sha256(pe.get_data(r['rva'], r['ranges'][0]['byte_size'])).hexdigest() == BODY_SHA[address]

    def capture(self, code, case):
        position = case.get('position', (0.25, -4.5, 12.0, -1.5, 3.0, 2.75))
        phase = case.get('phase', (0x23456789, 0xabcdef22, 0xffffffff, 0x76543210, 0x33333333, 0x92345678))
        position = tuple(struct.unpack('<2I', struct.pack('<d', v)) for v in position)
        phases = (*phase[:3], 24, 0x567890ab, *phase[3:], 82, 0xdef01234)
        args = (*range(13), *position[0], *position[1], *position[2], *phases[:5],
                *position[3], *position[4], *position[5], *phases[5:], 0xba987654)
        e = self.mapped(args, code)
        e.mem_map(0x760000, 4096)
        e.mem_write(CURSOR, words(POINTS))
        if not case.get('zero_sine'):
            e.mem_write(SINE, SINE_SAMPLE)
        e.reg_write(UC_X86_REG_FPCW, case.get('cw', 0x37f))
        e.reg_write(UC_X86_REG_FPSW, 0)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        if case.get('incoming_x87'):
            e.reg_write(UC_X86_REG_FPSW, 7 << 11)
            e.reg_write(UC_X86_REG_FPTAG, 0x3fff)
            e.reg_write(UC_X86_REG_FP7, (0x8000000000000000, 0x3fff))
        trace, locals_ = [], []

        def service(uc, address, _length, _data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            a, b, c = [read_word(uc, sp + 4 * i) for i in (1, 2, 3)]
            if address == ROTATE:
                trace.append(('rotate', b, c, read_word(uc, sp + 16)))
                return
            if address == COMBINE:
                args = tuple(read_word(uc, sp + 4 * i) for i in range(2, 8))
                trace.append(('combine', uc.mem_read(a, 36).hex(), *args))
                return
            if address == COPY:
                trace.append(('copy', b))
                locals_.append(a)
                kind = case.get('kind', 1) if len(locals_) == 1 else 2
                uc.mem_write(a, words(*range(13), kind, MESH if len(locals_) == 1 else LENS))
            elif address == PROJECT:
                rest = tuple(read_word(uc, sp + 4 * i) for i in range(4, 8))
                trace.append(('project', a, b, uc.mem_read(c, 36).hex(), *rest))
                uc.mem_write(CURSOR, words(POINTS + 24))
                if case.get('redirect'):
                    uc.mem_write(locals_[0] + 56, words(MESH + 32))
                    uc.mem_write(locals_[1] + 56, words(LENS + 32))
            elif address == QUEUE:
                trace.append(('queue', a, b, c, read_word(uc, sp + 16)))
            else:
                trace.append(('free', locals_.index(a), uc.mem_read(a, 60).hex()))
            uc.reg_write(UC_X86_REG_EAX, 0x12345678)
            uc.reg_write(UC_X86_REG_ECX, 0xabcdef12)
            uc.reg_write(UC_X86_REG_EDX, 0x1234abcd)

        def cursor(uc, _kind, address, size, value, op):
            if op == 'read':
                value = read_word(uc, address)
            trace.append((op, address, size, value))

        for address in CALLS.values():
            if address not in (ROTATE, COMBINE):
                e.mem_write(address, b'\xc3')
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        e.hook_add(UC_HOOK_MEM_READ, cursor, 'read', begin=CURSOR, end=CURSOR + 3)
        e.hook_add(UC_HOOK_MEM_WRITE, cursor, 'write', begin=CURSOR, end=CURSOR + 3)
        faults = execute(e, INSTANCE if code is None else CANDIDATE, args)
        assert e.reg_read(UC_X86_REG_FPCW) == case.get('cw', 0x37f)
        return dict(final=dict(faults=faults, cursor=read_word(e, CURSOR), tags=e.reg_read(UC_X86_REG_FPTAG),
                               depth=e.reg_read(UC_X86_REG_FPSW) & 0x3800,
                               exceptions=e.reg_read(UC_X86_REG_FPSW) & 0x3f,
                               incoming=e.reg_read(UC_X86_REG_FP7) if case.get('incoming_x87') else None,
                               dispatch=[call for call in trace if call[0] in ('project', 'queue', 'free')]),
                    accesses=trace)

    def compare(self, bodies):
        positions = (
            (0.25, -4.5, 12.0, -1.5, 3.0, 2.75),
            (1.0, 1 + 2**-52, 1 - 2**-53, -1.0, -1.0, -1.0),
            (1.125e30, -2e31, 1.7e35, 1e10, -2e25, -1e31),
            (-1.0e300, -8.9e303, 4e309, -1.0e297, -5.1e-300, 0.0),
            (-0.0, -0.0, -0.0, 0.0, 0.0, 0.0),
            (float('nan'), 1.0, float('inf'), 3.0, 0.0, float('inf')),
            (1.7e308, 2e150, -1.7e308, -1.7e308, 0.0, 1.7e308),
        )
        cases = [{}, {'phase': (0, 0, 0, 0, 0, 0)}, {'kind': 0}, {'kind': 2}, {'kind': -1},
                 {'redirect': True}, {'incoming_x87': True}, {'zero_sine': True}]
        qnan_a, qnan_b, snan = (struct.unpack('<d', struct.pack('<Q', bits))[0]
                                for bits in (0x7ff8000012345678, 0xfff8000087654321, 0x7ff0000023456789))
        positions += ((0.0, qnan_a, qnan_b, 1.0, 1.0, 1.0), (qnan_b, qnan_a, snan, 1.0, 1.0, 1.0))
        cases += [dict(position=position, cw=0x7f | precision | rounding)
                  for position, precision, rounding in product(positions, (0, 0x200, 0x300), (0, 0x400, 0x800, 0xc00))]
        rng = Random(0x45e880)
        for i in range(128):
            exponent = rng.choice((-1000, -126, -24, -5, 0, 24, 126, 512))
            position = tuple(rng.uniform(-8, 8) * 2.0**exponent for _ in range(6))
            phase = tuple(rng.getrandbits(32) for _ in range(6))
            cases.append(dict(position=position, phase=phase, cw=0x37f | ((i & 3) << 10)))
        return [row(str(case), self.capture(None, case), {name: self.capture(body, case) for name, body in bodies.items()})
                for case in cases]
