"""Compare sprite and triangle viewport state at both cdecl boundaries."""
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_INVALID, UcError
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, STACK, STOP, OriginalImage, digest, execute, read_word, row, words

CONFIGURE, CLIP, RESTORE = 0x456f60, 0x457020, 0x457170
CONFIGURE_SHA = 'b9bcf21802d579d076091d7908499681c374a5786d4b5c46ce5d981135950c93'
CLIP_SHA = '223c2cd20c7f79c950d9fc173d170037f4bde1047b285142be51fe551173dbcb'
RESTORE_SHA = '635cc8612df0e75ae8e7760faa6cd17b0730605c52c19d15184a89158f2092c7'
PIXELS, FIXED, SCREEN, VIEW = 0x4ba6f8, 0x50ebf0, 0x50ed20, 0x63f2b0
STATE = 0x710000
CLIP_DATA = dict(_g_spriteClipLeftFixed=FIXED, _g_spriteClipRightFixed=FIXED + 8,
                 _g_spriteClipTopFixed=FIXED + 16, _g_spriteClipBottomFixed=FIXED + 20,
                 _g_spriteClipLeft=SCREEN, _g_spriteClipTop=SCREEN + 4, _g_spriteClipRight=SCREEN + 8,
                 _g_spriteWidth=SCREEN + 12, _g_spriteClipBottom=SCREEN + 16, _g_spriteHeight=SCREEN + 24,
                 _g_triangleViewportState=VIEW)
CONFIG_DATA = dict(CLIP_DATA, _g_spritePixels=PIXELS, _g_spriteStride=FIXED + 4,
                   _g_spriteConfigOption=SCREEN + 20, _g_triangleViewportHeight=VIEW - 4,
                   _g_triangleViewportFramebuffer=VIEW + 36)
REGIONS = ((PIXELS, 4), (FIXED, 24), (SCREEN, 28), (VIEW - 4, 44))


class ViewportOracle(OriginalImage):
    def __init__(self, root, key):
        self.configure = key == 'configure'
        if self.configure:
            entry = (CONFIGURE, 187, CONFIGURE_SHA, RESTORE, 0x457188)
        else:
            entry = (CLIP, 225, CLIP_SHA, RESTORE, 0x4571a0)
        super().__init__(root, *entry, 63, RESTORE_SHA)
        self.entry = entry[0]
        self.bindings = CONFIG_DATA if self.configure else CLIP_DATA
        for address, n in REGIONS:
            assert self.image[address - BASE:address - BASE + n] == bytes(n)

    def observe(self, code, mode, width=320, height=200, bounds=(1, 2, 300, 180), pitch=336, option=37):
        caller = mode.startswith('restore')
        address = {'restore-view': VIEW - 4, 'restore-sprite': SCREEN, 'restore-fixed': FIXED,
                   'restore-fault': STATE + 4060}.get(mode, STATE)
        pixels = 0 if mode == 'null' else 0x12345678
        args = (pixels, pitch, width, height, option) if self.configure else bounds
        if caller:
            args = (address,)
        e = self.mapped(args, code, caller)
        e.mem_map(STATE, 4096)
        for base, size in REGIONS:
            e.mem_write(base, b'\xa5' * size)
        e.mem_write(SCREEN + 12, words(width))
        e.mem_write(SCREEN + 24, words(height))
        if caller:
            data = words(width, height, option, *bounds, pitch, 99, pixels)
            e.mem_write(address, data[:36] if mode == 'restore-fault' else data)
        trace = []

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = read_word(uc, address)
            trace.append((op, address, size, value & 0xffffffff))
            if op == 'write' and mode == 'change':
                if self.configure and address == PIXELS:
                    uc.mem_write(STACK + 8, words(480, 400, 250, 91))
                if self.configure and address == FIXED + 4:
                    uc.mem_write(STACK + 20, words(92))
                if not self.configure and address == SCREEN + 16:
                    uc.mem_write(STACK + 12, words(111, 112))

        observed = list(REGIONS)
        if caller:
            if address in (SCREEN, FIXED):
                observed = [(base, 40 if base == address else n) for base, n in REGIONS]
            observed.append((STATE, 4096))
        else:
            observed.append((STACK + 4, 4 * len(args)))
        for base, n in observed:
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=base, end=base + n - 1)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=base, end=base + n - 1)
        entry = RESTORE if caller else self.entry if code is None else CANDIDATE
        faults = execute(e, entry, () if mode == 'change' else args)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            stores = [t for t in trace if t[0] == 'write']
            if mode == 'restore-fault':
                assert faults and faults[0][1] == STATE + 4096 and not stores
            elif caller:
                assert not faults and result == 1
                if mode == 'restore':
                    assert len(stores) == (40 if bounds[2] <= width else 24)
            elif self.configure:
                assert result == 1 and len(stores) == 24
                if mode == 'change':
                    pitch, width, height, option = 480, 400, 250, 91
                assert read_word(e, PIXELS) == pixels
                assert e.mem_read(SCREEN, 28) == words(0, 0, width, width, height, option, height)
                assert e.mem_read(VIEW - 4, 44) == words(height, 0, height, 0, width, 0,
                                                        height << 8, pitch, 0, width << 8, pixels)
            else:
                left, top, right, bottom = bounds
                valid = 0 <= left < right <= width and 0 <= top < bottom <= height
                assert result == int(valid) and len(stores) == 16 * int(valid)
                if valid:
                    assert e.mem_read(SCREEN, 20) == words(left, top, right, width, bottom)
                    far_x, far_y = (111, 112) if mode == 'change' else (right, bottom)
                    assert e.mem_read(VIEW, 36) == words(top << 8, far_y, top, far_x, left,
                                                       bottom << 8, 0xa5a5a5a5, left << 8, right << 8)
        return dict(final=dict(result=result, faults=faults,
                               state=[digest(e.mem_read(base, n)) for base, n in observed]), accesses=trace)

    def guard(self, code, count):
        # Put the first absent argument just beyond the mapped stack page.
        e = self.mapped((), code)
        end = STACK + 0x800
        args = ((0x12345678, 336, 320, 200, 99) if self.configure else (0, 0, 20, 30))[:count]
        sp = end - 4 * (count + 1)
        e.mem_write(sp, words(STOP, *args))
        e.reg_write(UC_X86_REG_ESP, sp)
        faults, stores = [], []

        def fault(uc, kind, address, size, value, data):
            faults.append((kind, address, size))
            return False

        def store(uc, kind, address, size, value, data):
            stores.append((address, size, value & 0xffffffff))

        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        for base, n in REGIONS:
            e.hook_add(UC_HOOK_MEM_WRITE, store, begin=base, end=base + n - 1)
        try:
            e.emu_start(self.entry if code is None else CANDIDATE, STOP, count=1000)
        except UcError:
            if not faults:
                raise
        if code is None:
            assert faults and faults[0][1:] == (end, 4)
            assert stores == ([(PIXELS, 4, args[0])] if count and self.configure else [])
        return dict(final=dict(faults=faults, state=[digest(e.mem_read(a, n)) for a, n in REGIONS]),
                    accesses=stores)

    def compare(self, variants):
        cases = [(mode,) for mode in ('restore', 'restore-view', 'restore-sprite', 'restore-fixed',
                                      'restore-fault', 'change')]
        cases += [('restore', 320, 200, (0, 0, 321, 200)), ('restore', 1, 1, (0, 0, 1, 1))]
        if self.configure:
            cases += [('null',)]
            cases += [('surface', w, h, (), pitch, flags)
                      for w, h in ((320, 200), (0, 0), (-1, 1), (640, -200), (0x7fffffff, -0x80000000),
                                   (0x01000001, 0x00ffffff))
                      for pitch, flags in ((0, 0), (320, 3), (-640, 0xffffffff))]
        else:
            cases += [('clip', 320, 200, bounds) for bounds in (
                (0, 0, 320, 200), (1, 2, 3, 4), (-1, 0, 20, 30), (0, -1, 20, 30),
                (1, 1, 1, 2), (1, 1, 2, 1), (3, 0, 2, 1), (0, 3, 1, 2),
                (0, 0, 321, 200), (0, 0, 320, 201), (319, 199, 320, 200),
                (0, 0, -0x80000000, 100), (0, 0, 10, 0x7fffffff))]
            cases += [('size', n, n, (0, 0, 1, 1)) for n in (-0x80000000, -1, 0, 1, 2)]
            cases += [('wrap', n, n, (1, 2, n, n - 1)) for n in (0xffffff, 0x1000001, 0x7fffffff)]
        guards = [row(f'guard-{n}', self.guard(None, n),
                      {key: self.guard(code, n) for key, code in variants.items()})
                  for n in range(5 if self.configure else 4)]
        return guards + [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
