"""Recover signed metrics, fallback spaces and the loading screen's measured split."""
import json
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG, UC_X86_REG_FP7)

from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff
from table_init.contract import BASE, CANDIDATE, STACK, OriginalImage, digest, execute, read_word, row, words

WIDTH, LOAD, FTOL = 0x4564d0, 0x418a60, 0x46950c
WIDTH_SHA = 'f69343cc05e2d5113fe34847fd7ab817a81c430ebe0b59cd7320ca7193dbf066'
LOAD_SHA = 'ecb865ea4f079dfbb57944e1e638751303f16a083b5e2b5b1a67af1dae8ab239'
FONTS, ERROR, SPACE, PIXEL = 0x63f2e0, 0x4bab34, 0x47aec8, 0x47aed0
TEXT, FRAME, COPY = 0x710000, 0x563db0, 0x731000
SOURCE, BACK, SHADES = 0x720000, 0x72a000, 0x700000


def locked_conversion(root, image):
    relative = 'lib/LIBC.LIB'
    lock = json.loads((root / 'decomp/toolchain.lock.json').read_bytes())
    archive = (toolchain(root) / relative).read_bytes()
    assert digest(archive) == lock['files'][relative]
    members = {offset: data for offset, name, data in archive_records(archive)}
    member = members[848432]
    assert digest(member) == '5e43e666d1768c3996c9d8464bbf217819a8f34fc9e47e3d100da2192b65ad06'
    obj = Coff(member)
    text, empty = obj.sections
    code = text['data']
    assert not text['relocations'] and not empty['size']
    assert code == image[FTOL - BASE:FTOL - BASE + 39]
    return {'__ftol': ('ftol.obj', code)}


class FontOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, WIDTH, 397, WIDTH_SHA, LOAD, 0x418ab4, 257, LOAD_SHA)
        assert self.image[SPACE - BASE:PIXEL + 8 - BASE] == struct.pack('<dd', 0.35, 1 / 256)
        assert self.image[0x953b8:0x953c0] == b'LOADING\0'
        self.targets = {'__ftol': FTOL}
        self.runtime = locked_conversion(root, self.image)
        self.bindings = dict(_g_fonts=FONTS, _g_fileErrorLine=ERROR,
                             _g_fontSpaceFactor=SPACE, _g_fontPixelReciprocal=PIXEL)

    def observe(self, code, mode, proportional=1, text=b'A B', height=20, spacing=2,
                font_id=0, control=0x037f, language=0):
        caller = mode == 'loading'
        slot = (FONTS + 1600 * font_id) & 0xffffffff
        pointer = 0 if mode in ('null', 'fast') else TEXT
        args = (50,) if caller else (pointer, font_id)
        e = self.mapped(args, code, caller)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.mem_map(SHADES, 0x32000)
        e.mem_write(TEXT, text + b'\0')
        e.mem_write(ERROR, words(123))
        if mode != 'bad-slot':
            e.mem_write(slot, words(mode != 'unused', 0, 2 if mode == 'fast' else 0,
                                    proportional, spacing))
            e.mem_write(slot + 26, struct.pack('<H', height & 0xffff))
            for ch in (range(32, 128) if caller else (65, 66, 67, 90, -128, -1)):
                e.mem_write(slot + ch - 2, b'\x01')
                metric = 4 if caller else {66: -7, 67: 32767, 90: -32768}.get(ch, 4)
                e.mem_write(slot + 1088 + ch * 2, struct.pack('<h', metric))
            if mode == 'presence':
                e.mem_write(slot + 30, b'\x01')
                e.mem_write(slot + 1152, struct.pack('<h', 11))
                e.mem_write(slot + 63, b'\x02')
        if caller:
            for addr, value in ((0x525e94, BACK), (0x563d40, SOURCE), (0x5dfe64, SHADES),
                                (0x553000, 320), (0x563c10, 200), (0x4949c4, 1),
                                (0x50eb80, COPY), (0x552fd4, 0), (0x639933, language)):
                e.mem_write(addr, words(value))
            e.mem_write(SOURCE + 320 * 50, b'\x01' * 8000)
            e.mem_write(SOURCE + 320 * 100, b'\x02' * 8000)
            e.mem_write(SHADES + 256, b'\x01' * 256 + b'\x02' * 256)

        trace, frames, conversions = [], [], []
        changed = False

        def access(uc, kind, address, size, value, op):
            nonlocal changed
            if mode == 'live' and not changed and address == slot + 16:
                uc.mem_write(TEXT + 1, b'A\0')
                uc.mem_write(slot + 12, words(not proportional, 17))
                uc.mem_write(slot + 26, struct.pack('<H', 8))
                uc.mem_write(slot + 1088 + 65 * 2, struct.pack('<h', 33))
                changed = True
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

        def call(uc, address, size, data):
            if address == FTOL:
                conversions.append(uc.reg_read(UC_X86_REG_FP7))
                trace.append(('convert', conversions[-1]))
            else:
                stack = uc.reg_read(UC_X86_REG_ESP)
                frame = uc.mem_read(FRAME, 64000)
                frames.append((struct.unpack('<9I', uc.mem_read(stack + 4, 36)), digest(frame)))
                uc.reg_write(UC_X86_REG_EAX, 1)
                uc.reg_write(UC_X86_REG_ESP, stack + 4)
                uc.reg_write(UC_X86_REG_EIP, read_word(uc, stack))

        for lo, hi in ((FONTS - 2000, FONTS + 32 * 1600), (TEXT, TEXT + 2047),
                       (SPACE, PIXEL + 7), (0x4953b8, 0x4953b8 + 179)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=ERROR, end=ERROR)
        for address in (FTOL, COPY):
            e.hook_add(UC_HOOK_CODE, call, begin=address, end=address)
        start = LOAD if caller else WIDTH if code is None else CANDIDATE
        faults = execute(e, start, args)
        result = None if faults or caller else e.reg_read(UC_X86_REG_EAX)
        error = read_word(e, ERROR)
        fp = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
        if code is None:
            assert error == (1040 if font_id >= 30 or mode == 'unused' else 123)
            if mode in ('bad-slot', 'null'):
                assert faults and faults[0][1] == (slot + 8 if mode == 'bad-slot' else 0)
            else:
                assert not faults and fp[0] == control
                if caller:
                    assert len(frames) == 1
                    length = (7, 7, 11, 8, 6, 10)[language]
                    split = 106 + int((length * 6 + 20) * 50 * 0.0119)
                    expected = b'\x01' * split + b'\x02' * (320 - split)
                    assert e.mem_read(FRAME + 4 * 320, 8000) == expected * 25
                elif mode == 'fast':
                    assert result == 2 and not conversions
                else:
                    assert conversions
                    if mode == 'live':
                        assert changed and result == (71 if proportional else 62)
                    if mode == 'space' and height == 20 and control in (0x027f, 0x037f):
                        assert result == (7 if control == 0x027f else 6)
                    if mode == 'empty':
                        assert len(conversions) == 1 and result == 0
        return dict(final=dict(result=result, error=error, frames=frames, faults=faults,
                               fp=fp, conversions=conversions), accesses=trace)

    def compare(self, variants):
        cases = [('loading', 1, b'', 20, 2, 0, 0x027f, language) for language in range(6)]
        cases += [(mode, p, text) for p in (0, 1, 2) for mode, text in (
            ('empty', b''), ('fast', b''), ('unused', b'AB'), ('null', b''),
            ('presence', b'A B'), ('live', b'ABCA'), ('extreme', b'CZZAB'),
            ('missing', b'DE \x01'), ('signed', b'\xff\x80A'), ('stop', b'A\0B'))]
        cases += [('slot', p, b'A', 20, 2, i) for p in (0, 1) for i in (-1, 29, 30)]
        cases.append(('bad-slot', 0, b'', 1, 2, 5000))
        cases += [('space', 1, b' ', h, 77, 0, cw)
                  for cw in (0x007f, 0x027f, 0x037f, 0x077f, 0x0b7f, 0x0f7f)
                  for h in (-32768, -20, -1, 0, 1, 19, 20, 40, 32767)]
        cases += [('wrap', p, b'AB  ACZ', h, s) for p in (0, 1)
                  for h in (-32768, 32767) for s in (-2147483648, -1, 2147483647)]
        return [row(f'{i}-{args[0]}', self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for i, args in enumerate(cases)]


DRAW, NOTIFY, DISPATCH = 0x456660, 0x404380, 0x456d20
DRAW_SHA = 'f726ad45a7e5cf42d9fa835cdfcdaf008d57a7540556d9e8ff6c044d5e27d147'
NOTIFY_SHA = '7be6706dfe6b770bc28b61ae44375f5f1196e7c46453d60d16f35922610dc1a5'
TIMERS, DELTA, MESSAGES = 0x47e8d8, 0x4beb40, 0x4beb50


class DrawOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, DRAW, 978, DRAW_SHA, NOTIFY, 0x4043c2, 99, NOTIFY_SHA)
        assert self.image[SPACE - BASE:PIXEL + 8 - BASE] == struct.pack('<dd', 0.35, 1 / 256)
        assert self.image[TIMERS - BASE:TIMERS + 80 - BASE] == bytes(80)
        self.targets = {'__ftol': FTOL, '_Gfx_DrawDispatch': DISPATCH}
        self.runtime = locked_conversion(root, self.image)
        self.bindings = dict(_g_fonts=FONTS, _g_fontSpaceFactor=SPACE, _g_fontPixelReciprocal=PIXEL)

    def observe(self, code, mode, proportional, align, text=b'AB', control=0x037f):
        caller = mode == 'notify'
        font_id = {'invalid': 30, 'negative': -1}.get(mode, 0)
        slot = FONTS + 1600 * font_id
        pointer = 0 if mode in ('null', 'fast', 'invalid', 'unused') else TEXT
        x, y = (0x7fffffff, 0x80000001) if mode == 'wrap' else (0, -3)
        args = () if caller else (pointer, font_id, x, y)
        e = self.mapped(args, code, caller)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.mem_map(TEXT, 4096)
        e.mem_map(COPY, 4096)
        e.mem_write(TEXT, text + b'\0')
        e.mem_write(ERROR, words(123))
        e.mem_write(0x50ebbc, words(COPY))
        e.mem_write(slot, words(mode != 'unused', align, mode == 'fast', proportional,
                                0x7fffffff if mode == 'wrap' else 2))
        e.mem_write(slot + 26, struct.pack('<h', -19 if mode == 'wrap' else 20))
        for ch, metric in ((65, 4), (66, 5), (67, -7), (-1, 32767), (-128, -32768), (32, 11)):
            if ch == 32 and mode != 'space-present':
                continue
            e.mem_write(slot + ch - 2, b'\x01')
            e.mem_write(slot + 1088 + ch * 2, struct.pack('<h', metric))
            e.mem_write(slot + 128 + ch * 4, words(36 + ch))
        if caller:
            e.mem_write(0x552fd0, words(0))
            e.mem_write(DELTA, struct.pack('<d', 0.5))
            for i, t in ((1, 0.25), (3, 1.5)):
                e.mem_write(TIMERS + 8 * i, struct.pack('<d', t))
                e.mem_write(MESSAGES + 256 * i, b'AB\0')

        trace, draws, conversions = [], [], []
        realigned = False

        def access(uc, kind, address, size, value, op):
            nonlocal realigned
            if mode == 'realign' and address == slot + 16 and not realigned:
                uc.mem_write(slot + 4, words(2))
                realigned = True
            if op == 'read':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))

        def call(uc, address, size, data):
            if address == FTOL:
                conversions.append(uc.reg_read(UC_X86_REG_FP7))
                trace.append(('convert', conversions[-1]))
                return
            stack = uc.reg_read(UC_X86_REG_ESP)
            handle, point, transform = struct.unpack('<3I', uc.mem_read(stack + 4, 12))
            draws.append((handle, *struct.unpack('<ii', uc.mem_read(point, 8)), transform))
            trace.append(('draw', draws[-1]))
            uc.mem_write(point, words(100, 200))
            if mode == 'arguments':
                if len(draws) == 1:
                    uc.mem_write(TEXT + 256, b'AC\0')
                    uc.mem_write(STACK + 4, words(TEXT + 256))
                    uc.mem_write(STACK + 16, words(37))
                else:
                    uc.mem_write(STACK + 4, words(pointer))
                    uc.mem_write(STACK + 16, words(y))
            if mode in ('live', 'notify', 'extend') and len(draws) == 1:
                uc.mem_write(slot + 1088 + 65 * 2, struct.pack('<h', 12))
                uc.mem_write(slot + 4, words(0))
                uc.mem_write(slot + 63, b'\0')
                if not caller:
                    uc.mem_write(slot + 12, words(not proportional, 5))
                    uc.mem_write(slot + 26, struct.pack('<h', 9))
                    uc.mem_write(TEXT + 1, b'BC\0' if mode == 'extend' else b'C\0')
            uc.reg_write(UC_X86_REG_EAX, 0xffffffff)
            uc.reg_write(UC_X86_REG_ESP, stack + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, stack))

        for lo, hi in ((slot - 400, slot + 1599), (TEXT, TEXT + 2047), (SPACE, PIXEL + 7),
                       (MESSAGES, MESSAGES + 2559), (TIMERS, TIMERS + 79), (0x50ebbc, 0x50ebbc)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
        for lo, hi in ((TIMERS, TIMERS + 79), (ERROR, ERROR), (slot - 400, slot + 1599)):
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=lo, end=hi)
        for address in (FTOL, COPY):
            e.hook_add(UC_HOOK_CODE, call, begin=address, end=address)
        start = NOTIFY if caller else DRAW if code is None else CANDIDATE
        faults = execute(e, start, args)
        result = None if faults or caller else e.reg_read(UC_X86_REG_EAX)
        timers = struct.unpack('<10d', e.mem_read(TIMERS, 80))
        fp = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
        if code is None:
            assert read_word(e, ERROR) == 123
            if mode == 'null':
                assert faults and faults[0][1] == 0
            elif caller:
                assert not faults and timers[1] == 0 and timers[3] == 1
                assert draws == [(101, -6*256, 16*256, 0), (102, 8*256, 16*256, 0),
                                 (102, 0, 48*256, 0)]
            elif mode in ('unused', 'invalid', 'fast'):
                assert not faults and result == (2 if mode == 'fast' else 1040)
                assert not draws and not conversions
            else:
                assert not faults and result == 1 and conversions
                if mode == 'arguments':
                    assert draws[1][0] == 103 and draws[1][2] == 37 * 256
                if mode == 'live':
                    assert [d[0] for d in draws] == [101, 103]
                if mode == 'extend':
                    assert [d[0] for d in draws] == [101, 102, 103]
        return dict(final=dict(result=result, error=read_word(e, ERROR), draws=draws, timers=timers,
                               faults=faults, fp=fp, conversions=conversions), accesses=trace)

    def compare(self, variants):
        cases = [('notify', 1, 1)]
        cases += [(mode, p, 1) for mode in ('invalid', 'negative', 'unused', 'fast', 'null', 'realign', 'arguments')
                  for p in (0, 1)]
        cases += [(mode, p, a, text) for p in (0, 1, 2) for a in (0, 1, 2, -1)
                  for mode, text in (('normal', b'AB'), ('missing', b'AD B'), ('space-present', b'A B'),
                                     ('empty', b''), ('signed', b'\xff\x80C'), ('wrap', b'ABC B'),
                                     ('live', b'ABA'), ('extend', b'A'))]
        cases += [('space', 1, 1, b'A B', cw) for cw in (0x007f, 0x027f, 0x037f, 0x077f, 0x0b7f, 0x0f7f)]
        return [row(f'{i}-{args[0]}', self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for i, args in enumerate(cases)]
