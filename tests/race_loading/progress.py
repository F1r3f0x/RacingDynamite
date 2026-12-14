"""Check the restored loading rectangle and the split sent to both shade calls."""
import hashlib
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)

from font_scan.contract import LOAD, LOAD_SHA, WIDTH, FTOL, FRAME, locked_conversion
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

BLIT, PRESENT = 0x446240, 0x446410
BACKGROUND, STRIDE, FONT, SETTINGS = 0x525e94, 0x553000, 0x552fd0, 0x6393a0
LABELS, FACTOR, SOURCE, SHADE = 0x4953b8, 0x479818, 0x563d40, 0x5dfe64
PICTURE = 0x710000


class ProgressOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, LOAD, 257, LOAD_SHA, 0x418be0, 0x418bec, 96,
                         '0e262c486030b369fec444623715996f812baa919ef15c119f30bde95d145ead')
        self.targets = dict(_Font_GetTextWidth=WIDTH, __ftol=FTOL, _Race_ShadeBlit=BLIT,
                            _Race_PresentScreen=PRESENT)
        self.runtime = locked_conversion(root, self.image)
        self.bindings = dict(_g_variable525E94=BACKGROUND, _g_gameWidth553000=STRIDE,
                             _g_gameSurfaceBuffer563DB0=FRAME, _g_SystemFonts=FONT,
                             _g_gameSavedSettings=SETTINGS, _g_variable4953B8=LABELS,
                             _g_raceLoadingProgressFactor=FACTOR, _g_pGameSurfaceBuffer563D40=SOURCE,
                             _g_pShadeTable5DFE64=SHADE)
        assert self.image[FACTOR-BASE:FACTOR-BASE+8] == struct.pack('<Q', 0x3f885f06f6944673)
        labels = (b'LOADING', b'LADE...', b'CARICAMENTO', b'CARGANDO', b'LADDAR', b'CHARGEMENT')
        assert self.image[LABELS-BASE:LABELS-BASE+180] == b''.join(s.ljust(30, b'\0') for s in labels)

    def observe(self, code, mode, progress, language=0, measured=41, stride=320, control=0x037f):
        args = (progress,)
        e = self.mapped(args, code)
        e.reg_write(UC_X86_REG_FPCW, control)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.mem_map(PICTURE, 0x10000)
        e.mem_write(PICTURE, bytes(range(256))*256)
        e.mem_write(FRAME, b'\x8b'*24000)
        picture = {'alias': FRAME-0x34f, 'null': 0, 'cut': PICTURE+65536-0x400}.get(mode, PICTURE)
        for addr, value in ((BACKGROUND, picture), (STRIDE, stride), (FONT+4, 7),
                            (SETTINGS+0x593, language), (SOURCE, 0x720000), (SHADE, 0x730000)):
            e.mem_write(addr, words(value))
        calls, events = [], []
        trace = hashlib.sha256()
        copied = reads = widths = 0

        def access(uc, kind, address, size, value, op):
            nonlocal copied, reads, widths
            if op == 'r':
                if address == BACKGROUND:
                    reads += 1
                    if reads == 12 and mode == 'redirect':
                        uc.mem_write(BACKGROUND, words(PICTURE+401))
                if address == STRIDE:
                    widths += 1
                    if widths == 5 and mode == 'redirect':
                        uc.mem_write(STRIDE, words(397))
                    if widths == 30 and mode == 'live':
                        uc.mem_write(STRIDE, words(271))
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            else:
                copied += 1
            trace.update(struct.pack('<cIBQ', op.encode(), address, size, value & 0xffffffffffffffff))
            if copied >= 5157 or address in (STRIDE, FONT+4, SETTINGS+0x593):
                events.append((op, address, size, value, copied))

        def call(uc, pc, size, data):
            count = {WIDTH: 2, BLIT: 11, PRESENT: 0}[pc]
            sp = uc.reg_read(UC_X86_REG_ESP)
            packet = tuple(read_word(uc, sp+4+4*i) for i in range(count))
            events.append(('call', pc, packet, copied))
            calls.append((pc, packet))
            if mode == 'live' and pc == WIDTH:
                uc.mem_write(STRIDE, words(-311))
            if mode == 'live' and len(calls) == 2:
                uc.mem_write(STRIDE, words(635))
                uc.mem_write(SOURCE, words(0x720007))
                uc.mem_write(SHADE, words(0x730017))
            uc.reg_write(UC_X86_REG_EAX, measured if pc == WIDTH else 0xaabbccdd)
            uc.reg_write(UC_X86_REG_ECX, 0x55555555)
            uc.reg_write(UC_X86_REG_EDX, 0xdddddddd)

        for pc in (WIDTH, BLIT, PRESENT):
            e.mem_write(pc, bytes([0xc3]))
            e.hook_add(UC_HOOK_CODE, call, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=BASE, end=PICTURE+65535)
        faults = execute(e, LOAD if code is None else CANDIDATE, args)
        if code is None:
            if mode in ('null', 'cut'):
                assert len(faults) == 1 and not calls and copied == (0 if mode == 'null' else 74)
            else:
                assert not faults and copied == reads == 5157 and widths == 30
                assert calls[0] == (WIDTH, ((LABELS+30*language) & 0xffffffff, 7))
                assert [pc for pc, _ in calls] == [WIDTH, BLIT, BLIT, PRESENT]
                if progress == 50 and measured == 41 and stride == 320 and mode == 'normal':
                    assert calls[1][1] == (0x720000, 0, 50, 142, 75, FRAME, 0, 4, 0x730000, 320, 320)
                    assert calls[2][1] == (0x720000, 142, 100, 320, 125, FRAME, 142, 4, 0x730000, 320, 320)
                if mode == 'live':
                    assert calls[1][1][-1] == 0xfffffec9
                    assert calls[2][1][-3:] == (0x730017, 320, 271)
        return dict(final=dict(calls=calls, faults=faults, pixels=digest(e.mem_read(FRAME, 24000)),
                               control=e.reg_read(UC_X86_REG_FPCW), top=e.reg_read(UC_X86_REG_FPSW) & 0x3800),
                    accesses=[reads, copied, widths, trace.hexdigest(), events])

    def compare(self, variants):
        cases = [('normal', n, i) for i, n in enumerate((34, 40, 46, 52, 60, 70))]
        cases.extend(('normal', n) for n in (-2147483648, -1, 0, 1, 50, 100, 2147483647))
        cases.extend(('normal', 100, 0, 80, 640, cw) for cw in (0x007f, 0x027f, 0x037f, 0x0b7f))
        cases.extend([('normal', 13, 5, -25, 0), ('normal', 55, 1, 2147483647, 800),
                      ('normal', 100, -1, 0), ('normal', 99, 6, -20)])
        cases.extend((mode, 50) for mode in ('redirect', 'live', 'alias', 'null', 'cut'))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
