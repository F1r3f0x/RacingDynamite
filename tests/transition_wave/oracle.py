"""Observe signed and floating-point wave paths, including each table lookup."""
from itertools import product
import json
import struct
import zlib

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UcError
from unicorn.x86_const import (UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EFLAGS, UC_X86_REG_FP0,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from table_init.contract import (BASE, STACK, CANDIDATE, STOP, PRESERVED, VALUES, OriginalImage,
                                 digest, words, row)
from font_scan.contract import locked_conversion
from memory_digest import memory_digest

MENU, RACE = 0x4043f0, 0x438210
TICK, VIEW = 0x402c00, 0x436990
AUDIO, ASIN, FTOL = 0x403e70, 0x469652, 0x46950c
MODE, TABLE, MENU_FB, BLEND = 0x4be730, 0x47dc30, 0x4be840, 0x4be610
WIDTH, HEIGHT, SCREEN, LIGHT, SHADE = 0x553000, 0x563c10, 0x563db0, 0x553080, 0x5dfe64
BUFFER, GRADIENT, COLORS, END = 0xa00000, 0xa80000, 0xae0000, 0xb00000
FACTORS = {MENU: 0x479148, RACE: 0x47a608}
CALLS = {
    MENU: {'_Menu_UpdateAudio': AUDIO, '__CIasin': ASIN, '__ftol': FTOL},
    RACE: {'__CIasin': ASIN, '__ftol': FTOL},
}
DATA = {
    MENU: {'_g_menuResolutionMode': MODE, '_g_menuStartupTables': TABLE, '_g_menuFrameBuffer': MENU_FB,
           '_g_gameViewGradientTable': LIGHT, '_g_menuUnknown4be610': BLEND, '_g_menuWaveCoefficients': FACTORS[MENU]},
    RACE: {'_g_gameWidth553000': WIDTH, '_g_gameHeight563C10': HEIGHT, '_g_gameViewGradientTable': LIGHT,
           '_g_gameSurfaceBuffer563DB0': SCREEN, '_g_pShadeTable5DFE64': SHADE, '_g_raceWaveCoefficients': FACTORS[RACE]},
}
BODIES = {
    MENU: (MENU, 440, 'f9a88c5ff37057cccbca769a2533edb470e2c71df27c981fa3811de830c8f9fd',
           TICK, 0x40380f, 3307, 'c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e'),
    RACE: (RACE, 413, 'b6c1fa3db546f6562ff9bc5855cd8ab75ddad9b55202ca1b7c903770536e4c0c',
           VIEW, 0x437fcc, 5784, '0d38d70605aef2b37d3ba6193ad2b757f68cf56027a13d4fbca01519de91496f'),
}
NAMES = {MENU: '_Menu_DrawTransitionWave', RACE: '_Race_DrawTransitionWave'}
RANGES = {MENU: (0x40380f, 0x403868, 0x4038c1), RACE: (0x437e47, 0x437fcc)}
SEED = bytes((i*37+(i>>8)*59+13) & 255 for i in range(65536))
INITIAL = (SEED*8)[:480000]
TEXTURE = (SEED[::-1]*6)[:328000]
LOOKUP = bytes((i*7+((i>>8)^0x6a)*5+31) & 255 for i in range(65536))


def factors(entry):
    values = [-100., 300., 2., .5, .75]
    if entry == MENU:
        values.insert(0, 4.)
    return struct.pack('<'+'d'*len(values), *values)


def arguments(entry, progress):
    if entry == MENU:
        return struct.unpack('<II', struct.pack('<d', float(progress)))
    return progress & 0xffffffff,


class Wave(OriginalImage):
    def __init__(self, root, entry):
        super().__init__(root, *BODIES[entry])
        assert entry in (MENU, RACE)
        self.entry = entry
        self.runtime = locked_conversion(root, self.image)
        for address, n, sha in (
                (AUDIO, 16, 'c56948d4f11e88f1fbbca6aa022887e6a93c08e489e7a56e0c6613fd2c812317'),
                (ASIN, 10, '37af115be045e3d3448b7889f220327a29973976205c622cb3d3499f0b7734b4'),
                (0x46ce9e, 54, '1aeb650ac461783208704a7db9b140a77f930bf8c327a5006166f8b622288659'),
                (0x4bbc60, 32, 'c0026b0a46a3146c190db1b1cc5c8ad8b626c31edf5e74cffe86a894fffe484f')):
            assert digest(self.image[address-BASE:address-BASE+n]) == sha
        for address in RANGES[entry]:
            op, rel = struct.unpack_from('<Bi', self.image, address-BASE)
            assert op == 0xe8 and address+5+rel == entry
        index = FACTORS[entry]-BASE
        assert self.image[index:index+len(factors(entry))] == factors(entry)
        assert self.image[TABLE-BASE:TABLE-BASE+24] == words(320, 200, 640, 480, 800, 600)
        declared = json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']
        assert {n: declared[n]['va'] for n in DATA[entry]} == DATA[entry]


    def observe(self, code, profile, trace=True, verbose=False):
        entry = self.entry
        menu = entry == MENU
        width, height, progress, cw, effect = profile
        args = arguments(entry, progress)
        e = self.mapped(args, code)
        e.mem_write(STACK-0x700, b'\xaf'*0x700)
        e.reg_write(UC_X86_REG_FPCW, cw)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        e.mem_map(BUFFER, END-BUFFER)
        screen = BUFFER if menu else SCREEN
        shade = BLEND if menu else SHADE
        mode = 0 if width == 320 else 1 if width == 640 else 2
        dims = TABLE+8*mode if menu else WIDTH
        e.mem_write(screen, INITIAL)
        e.mem_write(GRADIENT, TEXTURE)
        e.mem_write(COLORS, LOOKUP)
        e.mem_write(COLORS+65536, LOOKUP[::-1])
        e.mem_write(LIGHT, words(GRADIENT))
        e.mem_write(shade, words(COLORS))
        if menu:
            e.mem_write(0x4be874, words(0))
            e.mem_write(MODE, words(mode))
            e.mem_write(dims, words(width, height))
            e.mem_write(MENU_FB, words(screen))
        else:
            e.mem_write(WIDTH, words(width))
            e.mem_write(HEIGHT, words(height))
        if effect == 'gradient-null':
            e.mem_write(LIGHT, words(0))
        if effect == 'overlap':
            e.mem_write(LIGHT, words(screen-240+9))
            e.mem_write(shade, words(screen))
        if effect == 'shade-null':
            e.mem_write(shade, words(0))
        if effect == 'tail':
            e.mem_write(LIGHT, words(END-248))
        if effect == 'unaligned':
            e.mem_write(LIGHT, words(GRADIENT+1))
            e.mem_write(shade, words(COLORS+1))
        if effect == 'bad-buffer':
            e.mem_write(MENU_FB, words(END-12))
        if effect == 'bad-mode':
            e.mem_write(MODE, words(0x02500000))
        events, calls, faults = [], [], []
        pixels = 0
        start = entry if code is None else CANDIDATE

        def boundary(uc, a, n, name):
            if a == AUDIO:
                event = (name,)
                if effect == 'audio':
                    uc.mem_write(MODE, words(1))
                    uc.mem_write(TABLE+8, words(323, 4))
            else:
                top = (uc.reg_read(UC_X86_REG_FPSW) >> 11) & 7
                event = (name, uc.reg_read(UC_X86_REG_FP0+top))
            calls.append(event)
            events.append(event)

        def access(uc, kind, address, size, value, op):
            nonlocal pixels
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            events.append((op, address, size, value & ((1 << (8*size))-1)))
            if op == 'w' and screen <= address < screen+480000:
                pixels += 1
                if pixels == 7:
                    if effect == 'late-narrow':
                        uc.mem_write(dims, words(13))
                    if effect == 'late-gradient':
                        uc.mem_write(LIGHT, words(GRADIENT+311))
                    if effect == 'late-shade':
                        uc.mem_write(shade, words(COLORS+65536))
                    if effect == 'late-buffer':
                        uc.mem_write(MENU_FB, words(BUFFER+203))
                    if effect == 'late-mode':
                        uc.mem_write(TABLE+8, words(17, 3))
                        uc.mem_write(MODE, words(1))
                    if effect == 'late-height':
                        uc.mem_write(dims+4 if menu else HEIGHT, words(1))

        def fault(uc, kind, address, size, value, unused):
            faults.append((kind, address, size))
            return False

        if trace:
            for name, address in CALLS[entry].items():
                e.hook_add(UC_HOOK_CODE, boundary, name, begin=address, end=address)
            for first, last in ((BASE, BASE+self.size), (BUFFER, END)):
                e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=first, end=last-1)
                e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=first, end=last-1)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(start, STOP, count=40000000)
        except UcError:
            if not faults:
                raise
        final = dict(faults=faults, image=memory_digest(e, BASE, self.size),
                     mapped=memory_digest(e, BUFFER, END-BUFFER), written=pixels,
                     args=bytes(e.mem_read(STACK, 4*(1+len(args)))).hex(),
                     buffer_crc=zlib.crc32(e.mem_read(screen, 480000)), calls=calls)
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            final['fp'] = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
        if not verbose:
            events = dict(count=len(events), first=events[:4], last=events[-4:],
                          sha256=digest(json.dumps(events, separators=(',', ':')).encode()))
        return dict(final=final, accesses=events)


    def compare(self, variants):
        assert set(variants) == {'candidate', 'negative'}
        results = []
        for profile in cases(self.entry):
            reference = self.observe(None, profile)
            assert self.observe(None, profile) == reference
            actual = {k: self.observe(v, profile) for k, v in variants.items()}
            label = json.dumps(profile, allow_nan=False, sort_keys=True, separators=(',', ':'))
            results.append(row(label, reference, actual))
        assert len(results) == (77 if self.entry == MENU else 61)
        assert sum(bool(r['original']['final']['faults']) for r in results) == (5 if self.entry == MENU else 3)
        assert results[0]['comparisons']['negative']['final_equal']  # inactive negative scale
        assert any(r['comparisons']['negative']['final']['buffer_crc'] != r['original']['final']['buffer_crc']
                   for r in results)
        return results

    def frames(self, code):
        """Additional bulk comparisons: complete final states, not per-access traces."""
        cases = []
        for width, height, ticks, extended, double in FRAMES:
            for cw, expected in ((0x37f, extended), (0x27f, double)):
                profile = (width, height, ticks, cw, 'whole-buffer')
                reference = self.observe(None, profile, trace=False)['final']
                assert not reference['faults'] and reference['buffer_crc'] == expected
                actual = self.observe(code, profile, trace=False)['final']
                assert actual == reference, (profile, reference, actual)
                cases.append(dict(profile=profile, original=reference, candidate=actual))
        return cases


# Checksums of the complete emulated framebuffer. A second independent native
# series is pinned in caller.c: real x87 and Unicorn are not interchangeable.
FRAMES = (
    (320, 200, 0, 1928384670, 1928384670),
    (320, 200, 11, 4268876145, 4268876145),
    (640, 480, 25, 503955249, 2459273857),
    (800, 600, 100, 1118313071, 1118313071),
    (321, 13, 1, 3601741461, 3601741461),
    (800, 600, 21, 2577571032, 2577571032),
    (320, 200, -1, 1928384670, 1928384670),
    (640, 480, 45, 2304310092, 2304310092),
)


def cases(entry):
    for width in (-640, -319, -1, 0, 319, 320, 321, 639, 640, 799, 800):
        for p in (0, 2):
            yield (width, 3, p, 0x37f, 'scale')
    for height in (-5, 0, 1, 2, 7, 8, 9, 11):
        yield (320, height, 1, 0x37f, 'height')
    for p in (-2147483648, -1073741823, -1, 0, 1, 2, 3, 100, 1073741824, 2147483647):
        yield (321, 5, p, 0x37f, 'edges')
    for precision, rounding in product((0x7f, 0x27f, 0x37f), range(0, 0x1000, 0x400)):
        yield (320, 7, 0.9375 if entry == MENU else 1, precision | rounding, 'round')
    for effect in ('gradient-null', 'shade-null', 'overlap', 'tail', 'unaligned', 'late-narrow',
                   'late-shade', 'late-height', 'late-gradient'):
        yield (320, 5, 0, 0x37f, effect)
    if entry == MENU:
        for effect in ('late-mode', 'late-buffer', 'bad-buffer', 'bad-mode', 'audio'):
            yield (320, 3, 0, 0x37f, effect)
        for p in ('-0.0', '0.125', '0.24999999999999997', '0.25', '0.25000000000000006',
                  '0.75', '1.5', '1e-320', 'nan', 'inf', '-inf'):
            yield (320, 5, p, 0x37f, 'fraction')
