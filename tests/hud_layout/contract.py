"""Check HUD layout selection before the first sprite handle is requested."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

SELECT, ASSETS = 0x41f3a0, 0x41e990
SELECT_SHA = '23f0b13fb9523929907884c4d82af22d57528efa019f2a77cb43b88abbb1cf77'
ASSETS_SHA = 'f375c4a24a933fca7575252548f3ab9db1f15b60515872bb62f86a84e08ebe81'
MODE, SIZE, SPLIT, FONT = 0x552fc0, 0x527f28, 0x55306c, 0x527f2c
TABLE, COLOR, POSITION = 0x563c80, 0x54f9d4, 0x553770
COMPACT, STANDARD, WIDE = 0x497bc8, 0x497be8, 0x497c08
CALLBACK = 0x710000
SELECTORS = (1, 0, 0, 0, 0, 0, 0, 0, 2, 1, 1, 1, 1, 1, 1, 0, 2, 1, 1, 1, 1, 1, 1, 0)


class LayoutOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, SELECT, 107, SELECT_SHA, ASSETS, 0x41ea80, 2574, ASSETS_SHA)
        self.bindings = dict(_g_gameResolutionMode=MODE, _g_ScreenSizeSetting=SIZE,
                             _g_IsSplitScreen=SPLIT, _g_raceHudFontLayoutIndex527F2C=FONT,
                             _g_raceHudLayoutSelectorTable=TABLE, _g_ActiveFontColor=COLOR,
                             _g_SpeedoPosition=POSITION, _g_raceHudPositionCompact=COMPACT,
                             _g_raceHudPositionStandard=STANDARD, _g_raceHudPositionWide=WIDE)
        e = self.mapped((), None)
        assert e.mem_read(TABLE, 96) == bytes(96)
        assert e.mem_read(COMPACT, 96) == words(15, 32, 42, 52, 4, -20, -18, -11,
                                                20, 46, 59, 72, 8, -40, -44, -29,
                                                40, 98, 124, 150, 16, -80, -88, -56)
        # Execute the table stores from Race_InitSceneAndCars before its own selection.
        e.emu_start(0x41b5ce, 0x41b669, count=64)
        assert e.reg_read(UC_X86_REG_EIP) == 0x41b669
        assert e.mem_read(TABLE, 96) == words(*SELECTORS)

    def observe(self, code, mode, resolution, size, split, override=None):
        caller = mode == 'assets'
        index = ((resolution * 4 + size) * 2 + split) & 0xffffffff
        address = (TABLE + 4 * index) & 0xffffffff
        e = self.mapped((), code, caller)
        e.mem_map(CALLBACK, 4096)
        e.mem_write(0x50ebc0, words(CALLBACK))
        e.mem_write(TABLE, words(*SELECTORS))
        e.mem_write(MODE, words(resolution))
        e.mem_write(SIZE, words(size, 123))
        e.mem_write(SPLIT, words(split))
        e.mem_write(COLOR, words(0))
        e.mem_write(POSITION, words(0x11223344))
        if override is not None:
            e.mem_write(address, words(override))
        trace, sprites = [], []

        def access(uc, kind, addr, length, value, op):
            if op == 'write' and addr == FONT and value == 6 and mode == 'live':
                uc.mem_write(address, words(0))
                uc.mem_write(MODE, words(0))
                uc.mem_write(SIZE, words(0))
                uc.mem_write(SPLIT, words(0))
            if op == 'read':
                value = int.from_bytes(uc.mem_read(addr, length), 'little')
            trace.append((op, addr, length, value & 0xffffffff))

        def capture(uc, pc, length, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            desc, handle = struct.unpack('<II', uc.mem_read(sp + 4, 8))
            assert desc and not handle
            fields = struct.unpack('<7I', uc.mem_read(desc + 4, 28))
            sprites.append((len(trace), fields, read_word(uc, FONT),
                            read_word(uc, COLOR), read_word(uc, POSITION)))
            uc.reg_write(UC_X86_REG_EAX, 0)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

        for addr in {MODE, SIZE, SPLIT, FONT, COLOR, POSITION, address}:
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=addr, end=addr)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=addr, end=addr)
        e.hook_add(UC_HOOK_CODE, capture, begin=CALLBACK, end=CALLBACK)
        start = ASSETS if caller else SELECT if code is None else CANDIDATE
        faults = execute(e, start)
        state = [read_word(e, addr) for addr in (FONT, COLOR, POSITION)]
        if code is None:
            if mode == 'fault':
                assert faults and faults[0][1] == address
                assert state == [6, 0, 0x11223344]
            else:
                assert not faults
                layout = read_word(e, address)
                if mode == 'live':
                    assert layout == 0 and state == [7, 0, COMPACT]
                pos = {0: COMPACT, 1: STANDARD, 2: WIDE}.get(layout, 0x11223344)
                assert state == [7 if resolution else 6, layout, pos]
                if caller:
                    assert len(sprites) >= 50 and sprites[0][1][4] == 123
                    assert all(list(sprite[2:]) == state for sprite in sprites)
                else:
                    expected = [FONT] + ([FONT] if resolution else [])
                    if layout in (0, 1):
                        expected.append(POSITION)
                    expected.append(COLOR)
                    if layout == 2:
                        expected.append(POSITION)
                    assert [t[1] for t in trace if t[0] == 'write'] == expected
        return dict(final=dict(state=state, faults=faults, sprite_count=len(sprites)),
                    accesses=dict(trace=trace, sprites=digest(repr(sprites).encode())))

    def compare(self, variants):
        cases = [('table', r, s, split) for r in range(3) for s in range(4) for split in range(2)]
        cases += [('assets', 1, 2, 1, value) for value in (0, 1, 2, 3)]
        cases += [('modified', r, 1, 0, value) for r in (0, 2) for value in (-1, 0, 1, 2, 7)]
        cases += [('live', 1, 2, 1), ('wrap', 0x20000000, 1, 0), ('negative', -1, 4, 1),
                  ('adjacent', 0, 0, -1, 2), ('fault', 0x100000, 0, 0)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
