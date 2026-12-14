"""Texture sampling, caller-visible updates and clamping in the lightmap baker."""
import struct

from unicorn import UC_HOOK_BLOCK, UC_HOOK_CODE, UC_HOOK_INTR, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_FPCW, UC_X86_REG_FPSW,
                               UC_X86_REG_FPTAG, UC_X86_REG_FP7)

from font_scan.contract import FTOL, locked_conversion
from table_init.contract import BASE, STACK, CANDIDATE, STOP, OriginalImage, digest, execute, row, words

ENTRY, SCALE = 0x464c00, 0x47aef8
BODY_SHA = '8905f3599de2db5e15d980554b66214e4feee54bbf5933a267caac30e03703f2'
BAKE_SHA = '0d5b17fe02d31906e961826f3cc6bfb5c415a645255fefb95edbc975aef9da87'
SURFACE, MATRIX, TEX, LIGHT, OUT, END = 0x710000, 0x710100, 0x711000, 0x712000, 0x713000, 0x714000
UNIT = (0, 0, 1, 0, 0, 1)


class ModulationOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 996, BODY_SHA, 0x463cd0, 0x4647a9, 3760, BAKE_SHA)
        assert self.image[SCALE - BASE:SCALE - BASE + 4] == struct.pack('<f', 65536)
        self.targets = {'__ftol': FTOL}
        self.runtime = locked_conversion(root, self.image)
        self.bindings = {'_g_math3dLightmapScale': SCALE}
        self.samples = bytes((i * 89 + (i >> 3) * 71 + 221) & 255 for i in range(2048))

    def observe(self, code, mode, width=5, height=3, coords=UNIT, control=0x037f):
        surface, matrix, tex, light, dst = SURFACE, MATRIX, TEX, LIGHT, OUT
        pitch, light_stride, dst_stride = 9, 20, 17
        u0, v0, u1, v1 = 0, 0, 5, 3
        tex_width = 0 if mode == 'zero-period' else 4
        if mode == 'zero-period':
            coords = (0, 0, 0, 0, 1, 0)
        if mode == 'backward':
            pitch, light_stride, dst_stride = -7, -21, -19
        if mode == 'fraction':
            u0, v0, u1, v1 = -98303, -65535, 2, -2
        if mode == 'overflow-x':
            u1 = 32768
        if mode == 'overflow-y':
            v1 = 32768
        if mode == 'bad-surface':
            surface = END - 8
        if mode == 'bad-uv':
            matrix = END - 76
        if mode == 'bad-texel':
            tex = END - 5
        if mode == 'bad-light':
            light = END - 4
        if mode == 'bad-dst':
            dst = END - 7
        if mode == 'same':
            tex = light = dst
        if mode in ('descriptor', 'matrix', 'light', 'texture'):
            dst = dict(descriptor=surface + 16, matrix=matrix + 12,
                       light=light + 2, texture=tex + 1)[mode]
        args = (*range(91, 97), light, u0, v0, u1, v1, light_stride, dst, width, height,
                dst_stride, matrix, surface)
        e = self.mapped(args, code)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        if mode == 'live-stack':
            e.reg_write(UC_X86_REG_FP7, (0xc000000000000000, 0x3fff))
            e.reg_write(UC_X86_REG_FPTAG, 0x3fff)
            e.reg_write(UC_X86_REG_FPSW, 7 << 11)
        e.mem_map(SURFACE, END - SURFACE)
        e.mem_write(TEX - 1024, self.samples)
        e.mem_write(LIGHT - 1024, self.samples[::-1])
        e.mem_write(OUT - 1024, b'\xcc' * 2048)
        if mode == 'white':
            e.mem_write(TEX, b'\xff' * 256)
            e.mem_write(LIGHT, b'\xff' * 256)
        e.mem_write(surface, words(0, tex_width, 3, 0, tex, pitch)[:END - surface])
        for address, value in zip((12, 16, 32, 36, 72, 76), coords):
            if matrix + address < END:
                e.mem_write(matrix + address, struct.pack('<f', value))
        trace, conversions = [], []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & 0xffffffff))

        def converted(uc, pc, size, data):
            conversions.append(uc.reg_read(UC_X86_REG_EAX))
            trace.append(('converted', conversions[-1], uc.reg_read(UC_X86_REG_FPCW)))

        e.hook_add(UC_HOOK_CODE, converted, begin=FTOL + 38, end=FTOL + 38)
        e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=SURFACE, end=END - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=SURFACE, end=END - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=STACK + 4, end=STACK + 72)
        entry = ENTRY if code is None else CANDIDATE
        if mode == 'zero-period':
            # A nonzero vertical U step repeatedly subtracts a zero period.
            # Check the bounded stall and absence of later memory effects.
            blocks = []

            def block(uc, pc, size, data):
                blocks.append(pc)

            e.hook_add(UC_HOOK_BLOCK, block)
            e.emu_start(entry, STOP, count=4096)
            assert e.reg_read(UC_X86_REG_EIP) != STOP and len(conversions) == 4
            assert len(blocks) >= 100 and len(set(blocks[-100:])) <= 2
            assert trace[-1][:2] == ('r', surface + 20)
            faults = [('stalled', 4096)]
        elif mode in ('divide', 'overflow-x', 'overflow-y'):
            faults = []

            def interrupt(uc, number, data):
                faults.append(('interrupt', number))
                uc.emu_stop()

            e.hook_add(UC_HOOK_INTR, interrupt)
            e.emu_start(entry, STOP, count=200000)
            assert faults == [('interrupt', 0)] and len(conversions) == 4
        else:
            faults = execute(e, entry)
        incoming = bytes(e.mem_read(STACK + 4, 72))
        state = () if faults else (e.reg_read(UC_X86_REG_FPCW), e.reg_read(UC_X86_REG_FPSW) >> 11 & 7,
                                   e.reg_read(UC_X86_REG_FPTAG))
        if not faults and mode == 'live-stack':
            assert e.reg_read(UC_X86_REG_FP7) == (0xc000000000000000, 0x3fff)
        if code is None:
            if mode.startswith('bad-'):
                assert len(faults) == 1
            elif mode not in ('zero-period', 'divide', 'overflow-x', 'overflow-y'):
                assert not faults and len(conversions) == 6
                updated = list(args)
                updated[12] += max(height, 0) * dst_stride
                assert incoming == words(*updated)
                expected_state = (control, 7, 0x3fff) if mode == 'live-stack' else (control, 0, 0xffff)
                assert state == expected_state
            if mode == 'white':
                writes = [event[3] for event in trace if event[0] == 'w' and dst <= event[1] < dst + 3]
                assert writes == [252, 255] * 3
            if mode == 'identity':
                for y in range(height):
                    for x in range(width):
                        texture = e.mem_read(tex + 3 * (pitch * y + x), 3)
                        rgb = e.mem_read(light + light_stride * y + x * 3, 3)
                        expected = bytes(min(255, a * b // 128) for a, b in zip(texture, rgb))
                        assert e.mem_read(dst + y * dst_stride + x * 3, 3) == expected
        return dict(final=dict(memory=digest(e.mem_read(SURFACE, END - SURFACE)),
                               args=incoming.hex(), faults=faults, state=state), accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('backward', 'fraction', 'zero-period', 'bad-surface', 'bad-uv', 'bad-texel',
                                      'bad-light', 'bad-dst', 'same', 'descriptor', 'matrix', 'light',
                                      'texture', 'white', 'live-stack')]
        cases += [('divide', 0, 1), ('divide', 1, 0), ('overflow-x', -1, 3), ('overflow-y', 3, -1),
                  ('identity', 4, 3), ('empty', -3, 2), ('empty', 1, -2), ('empty', 16777217, -1)]
        for i, coords in enumerate((UNIT, (1, 1, 1, 1, 1, 1), (2, 3, 2, 3, 2, 3),
                                    (-1, -2, 3, 5, -4, 1), (0, 0, 5, 0, 0, 3),
                                    (.1, -.2, 12.9, -.999, -1.2, -8.4567),
                                    (.75, .25, -.25, 1, .375, 3.75),
                                    (-.00001, -2.25, 0, 1.99999, .33333, 4),
                                    (1.25, 1, 1, -7.5, -5, .1),
                                    (float('inf'), 0, 1, 0, float('nan'), 1))):
            for control in (0x037f, 0x027f, 0x007f, 0x077f, 0x0b7f, 0x0f7f):
                cases.append((f'uv-{i}-{control:x}', 5, 3, coords, control))
        return [row('-'.join(map(str, args[:3])), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
