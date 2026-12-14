"""Check menu span and border drawing against the Windows node renderer."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

BACKGROUND, NODE, FILL, GLYPH = 0x401190, 0x4011c0, 0x4016d0, 0x401730
NODE_SHA = '583dd156579e473a7de80266242ff37f92fca9d789c37d54fb8f3e4a408e011a'
BACKGROUND_SHA = '1f6bca41ea6d020185f5429ec6d0b32b34beaf770df1268bc2a04e15bc0e5919'
PAGE, END, SRC, DST = 0x710000, 0x722000, 0x711000, 0x71c000
PITCH, SURFACE, MAP, LOWER = 0x4bcc40, 0x4bcc44, 0x4bcc48, 0x4bcd48
BUFFER, UPPER, SPAN, HEAD = 0x4bcd50, 0x4bcd54, 0x4bcd58, 0x47c030
TILES = bytes((i + 11) % 256 if i % 7 else 0 for i in range(0x9358))


class NodeOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, NODE, 1293, NODE_SHA, BACKGROUND, 0x4011af, 48, BACKGROUND_SHA)
        assert self.image[HEAD - BASE:HEAD - BASE + 16] == words(0) + b'MenuBkg.dat\0'
        assert self.image[PITCH - BASE:SPAN - BASE + 4] == bytes(SPAN + 4 - PITCH)
        self.targets = dict(_Menu_FillSpan=FILL, _Menu_DrawGlyph=GLYPH)
        self.bindings = dict(_g_menuBackgroundStorage=HEAD, _g_menuDrawPitch=PITCH,
                             _g_menuDrawSurface=SURFACE, _g_menuBackgroundBuffer=BUFFER,
                             _g_menuGlyphRemapLower=LOWER, _g_menuGlyphRemapUpper=UPPER,
                             _g_menuSpanRemapMode=SPAN)

    def observe(self, code, mode, neighbors, flags=0, width=48):
        caller = mode.startswith('walk')
        pitch = -160 if mode == 'backward' else 160
        dst = DST + 15000 if pitch < 0 else DST
        args = (dst, pitch) if caller else (PAGE,)
        e = self.mapped(args, code, caller)
        e.mem_map(PAGE, END - PAGE)
        e.mem_write(SRC, TILES)
        e.mem_write(DST, b'\xa5' * (END - DST))
        e.mem_write(MAP, bytes((i + 37) % 256 for i in range(256)))
        e.mem_write(BUFFER, words(SRC))
        if not caller:
            e.mem_write(PITCH, words(pitch, END - 31 * pitch if mode == 'fault' else dst))
        e.mem_write(HEAD, words(0 if mode == 'outside' else PAGE))
        nodes = [(0, 0, 1, flags), *neighbors]
        for i, (left, right, y, flag) in enumerate(nodes):
            address = PAGE + 32 * i
            successor = address + 32 if i + 1 < len(nodes) else 0
            e.mem_write(address, words(32 + left, 32 + width + right, y, 0, flag, successor))

        trace, calls = [], []
        writes = bytearray()

        def store(uc, kind, address, size, value, data):
            if PAGE <= address < END or PITCH <= address <= SPAN or address == HEAD:
                writes.extend(words(address, size, value))
                if address < PAGE:
                    trace.append(('state', len(writes), address, size, value & 0xffffffff))

        def call(uc, address, size, data):
            stack = uc.reg_read(UC_X86_REG_ESP)
            if address == FILL:
                # The high bytes of the color argument are ignored by Menu_FillSpan.
                params = struct.unpack('<IIB', uc.mem_read(stack + 4, 9))
            else:
                params = struct.unpack('<5I', uc.mem_read(stack + 4, 20))
            trace.append(('call', len(writes), address, params, read_word(uc, UPPER),
                          read_word(uc, LOWER), read_word(uc, SPAN)))
            calls.append(params)
            if mode == 'live' and len(calls) == 1:
                uc.mem_write(PAGE, words(40, 88, 1, 2))
                uc.mem_write(BUFFER, words(SRC + 16))
                uc.mem_write(SPAN, words(1))
                uc.mem_write(PITCH, words(144, DST + 50))

        e.hook_add(UC_HOOK_MEM_WRITE, store)
        for address in (FILL, GLYPH):
            e.hook_add(UC_HOOK_CODE, call, begin=address, end=address)
        start = BACKGROUND if caller else NODE if code is None else CANDIDATE
        faults = execute(e, start, args)
        if code is None:
            if mode == 'fault':
                assert faults and faults[0][1] == END + 45 and writes
            else:
                assert not faults
                assert sum(len(c) == 3 for c in calls) == 24 * (len(nodes) if caller else 1)
                if mode == 'outside':
                    assert [c[0] - SRC for c in calls[24:]] == [0, 0x260, 0x130, 0x390]
                if mode in ('upper-first', 'lower-first'):
                    offsets = [c[0] - SRC for c in calls[24:]]
                    assert offsets == [0x4c0, 0x44e0] + ([0x390] if mode == 'upper-first' else [])
        return dict(final=dict(faults=faults, arena=digest(e.mem_read(PAGE, END - PAGE)),
                               globals=e.mem_read(PITCH, SPAN + 4 - PITCH).hex()),
                    accesses=dict(events=trace, writes=digest(writes)))

    def compare(self, variants):
        above, below = (0, 0, 0, 1), (0, 0, 2, 0)
        cases = [(mode, []) for mode in ('outside', 'live', 'fault', 'backward', 'walk-single')]
        cases += [('width', [], f, w) for f in (-1, 0, 1, 2) for w in (-2, 0, 1, 47)]
        cases += [('edge', [(d, d, y, 1)]) for y in (0, 2)
                  for d in (-16, -15, -14, -13, -1, 0, 1, 13, 14, 15, 16)]
        cases += [('overlap', [(a, b, 0, 0)], 1)
                  for d in (-3, -2, 0, 1) for a, b in ((-50, -48 - d), (48 + d, 50))]
        cases += [('upper-first', [above, below]), ('lower-first', [below, above]),
                  ('walk-three', [above, below]), ('walk-reversed', [below, above], 1),
                  ('repeat', [above, above, (2, -3, 0, 2), below]),
                  ('unrelated', [(3, -4, 1, 0), (0, 0, 4, 1)])]
        return [row(f'{i}-{args[0]}', self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for i, args in enumerate(cases)]
