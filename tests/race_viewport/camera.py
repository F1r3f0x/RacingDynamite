"""Observe the five camera publications during viewport setup."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_FPCW, UC_X86_REG_FPSW,
                               UC_X86_REG_FPTAG, UC_X86_REG_FP7)

from font_scan.contract import FTOL, locked_conversion
from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

VIEWPORT, CAMERA, NUMERIC = 0x4471e0, 0x63c5f0, 0x47adc0
FIRST, SECOND, END = 0x710100, 0x710200, 0x711000


class CameraOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, VIEWPORT, 146, 'e21c4343e88b343bec26c892f342097c930927e2b0e859dee2597d8d75fff1fe',
                         0x43e2a0, 0x43e5a9, 1015, '1237104055161942109a122f87c7b33d0251e09753c63dedf30729b2ac664b6f')
        self.targets = {'__ftol': FTOL}
        self.runtime = locked_conversion(root, self.image)
        self.bindings = dict(_g_lisaProjectionNumeric=NUMERIC, _g_lisaCamera=CAMERA)
        expected = struct.pack('<7df', .003125, 253, .005, 207.45999999999998,
                               .004166666666666667, 1/3, 40, .5)
        assert self.image[NUMERIC-BASE+16:NUMERIC-BASE+76] == expected
        assert self.image[CAMERA-BASE:CAMERA-BASE+4] == words(0)

    def linked_body(self, raw):
        return bind_body(Coff(raw).function('_Lisa_SetCameraViewport'), CANDIDATE, self.targets, self.bindings)

    def observe(self, code, mode, width, height, control=0x037f, depth=0):
        args = (width, height)
        e = self.mapped(args, code)
        e.reg_write(UC_X86_REG_FPCW, control)
        for i in range(depth):
            e.reg_write(UC_X86_REG_FP7-i, (0xc000000000000000, 0x3fff+i))
        top, tags = (8 - depth) % 8, 0xffff >> (2*depth)
        e.reg_write(UC_X86_REG_FPTAG, tags)
        e.reg_write(UC_X86_REG_FPSW, top << 11)
        e.mem_map(END-4096, 4096)
        e.mem_write(END-4096, b'\x5a' * 4096)
        ptr = int(mode[4:]) if mode.startswith('cut-') else None
        camera = END - ptr if ptr else {'null': 0, 'odd': FIRST+3, 'alias': CAMERA-128}.get(mode, FIRST)
        e.mem_write(CAMERA, words(camera))
        trace = []
        conversions = 0

        def convert(uc, pc, size, data):
            nonlocal conversions
            conversions += 1
            trace.append(('conversion', conversions))
            if (mode == 'before' and conversions == 1) or (mode == 'after' and conversions == 2):
                uc.mem_write(CAMERA, words(SECOND))

        def access(uc, kind, address, size, value, op):
            if op == 'r' and NUMERIC <= address < NUMERIC + 96:
                return
            assert size == 4
            trace.append((op, address, read_word(uc, address) if op == 'r' else value & 0xffffffff))

        e.hook_add(UC_HOOK_CODE, convert, begin=FTOL, end=FTOL)
        e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=BASE, end=END-1)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=BASE, end=END-1)
        faults = execute(e, VIEWPORT if code is None else CANDIDATE, args)
        eax = None if faults else e.reg_read(UC_X86_REG_EAX)
        state = None if faults else (e.reg_read(UC_X86_REG_FPCW), e.reg_read(UC_X86_REG_FPSW) >> 11 & 7,
                                     e.reg_read(UC_X86_REG_FPTAG))
        if not faults:
            for i in range(depth):
                assert e.reg_read(UC_X86_REG_FP7-i) == (0xc000000000000000, 0x3fff+i)
        if code is None:
            if mode == 'null' or ptr:
                assert len(faults) == 1 and faults[0][1] == (END if ptr else 128)
            else:
                dest = SECOND if mode == 'before' else camera
                assert not faults and eax == 0 and state == (control, top, tags)
                assert trace[:2] == [('conversion', 1), ('r', CAMERA, dest)]
                assert conversions == 5
                assert [addr-dest for op, addr, *rest in trace if op == 'w'] == [128, 132, 136, 156, 160]
                if width == 320 and height == 200 and control == 0x037f:
                    assert [t[2] for t in trace if t[0] == 'w'] == [253, 207, 24, 160, 100]
        return dict(final=dict(eax=eax, state=state, faults=faults, heap=digest(e.mem_read(END-4096, 4096)),
                               globals=e.mem_read(CAMERA, 40).hex()), accesses=trace)

    def compare(self, variants):
        cases = [(m, 320, 200) for m in ('null', 'cut-128', 'cut-132', 'cut-136', 'cut-156', 'cut-160',
                                       'alias', 'before', 'after', 'odd')]
        for w, h in ((0, 0), (320, 200), (640, 480), (800, 600), (160, 200), (-3, -5), (1, -1),
                     (639, 479), (32000, 24000), (0x7fffffff, -0x80000000), (-0x80000000, 0x7fffffff)):
            for precision in (0x007f, 0x027f, 0x037f):
                for rounding in (0, 0x400, 0x800, 0xc00):
                    cases.append(('viewport', w, h, precision | rounding, 0))
        for index in range(48):
            width = ((index * 1664525 + 1013904223) * 97 & 0xffffffff) - 0x80000000
            height = ((width * 22695477 + 1) & 0xffffffff) - 0x80000000
            cases.append(('wide', width, height, (0x7f, 0x27f, 0x37f)[index % 3] | ((index % 4) << 10)))
        for depth in (1, 2, 3):
            cases.append(('live', 640, 400, 0x37f, depth))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
