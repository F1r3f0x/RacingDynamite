"""Observe race allocation boundaries and the live PLC segment conversion."""

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

STAGE, SEGMENTS, LUT = 0x418b70, 0x41b360, 0x41b400
POOL, BYTES, CREATE, CALLOC, FATAL = 0x55307c, 0x494980, 0x45ad80, 0x45afb0, 0x446560
LOOKUP, RENDER, PLAYERS, SCREEN, SPLIT = 0x525e64, 0x63f2d8, 0x552ffc, 0x563d40, 0x55306c
SETTINGS, ASSETS = 0x419260, 0x418dd0
PLC, DEST, PLACEMENTS, BUFFER = 0x54f9cc, 0x552e40, 0x710000, 0x711000
RAW, SHADE, LISA_TABLE, LISA_SHADE, GENERATE = 0x563cf8, 0x5dfe64, 0x63c5b4, 0x63c5f4, 0x402940
STAGE2 = '0e262c486030b369fec444623715996f812baa919ef15c119f30bde95d145ead'


class LoadOracle(OriginalImage):
    def __init__(self, root, entry):
        self.entry = entry
        self.targets = {'_Mem_Calloc': CALLOC}
        self.bindings = {'_g_raceMemoryPool': POOL}
        if entry == STAGE:
            super().__init__(root, STAGE, 108, '6e7390ff719c639af1262618e6f99f534817bc676c3793128ac1b4a2645ba64a',
                             0x4172b0, 0x4173e0, 2664, 'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2')
            self.targets.update(_Mem_CreatePool=CREATE, _Mem_FatalOutOfMemory=FATAL,
                                _Race_LoadSavedSettings=SETTINGS, _Race_LoadTrackAssets=ASSETS)
            self.bindings.update(_g_pGameColorLookup=LOOKUP, _g_spriteRenderLookup=RENDER,
                                 _g_pGameSurfaceBuffer=SCREEN, _g_pGamePlayers=PLAYERS,
                                 _g_raceMemoryBytesAllocated=BYTES, _g_IsSplitScreen=SPLIT)
        elif entry == SEGMENTS:
            super().__init__(root, SEGMENTS, 150, 'b256cd74b4cc5bae9c457874738a7ba2fc60bcc97c468ea9b3f7633d9aad78a2',
                             0x418be0, 0x418be0, 96, STAGE2)
            self.bindings.update(_g_pActivePLC=PLC, _g_TrackSegmentTable=DEST)
        else:
            assert entry == LUT
            super().__init__(root, LUT, 102, '7f87649dac7f01cff687c6e097aa407a63e05eeaebed14d85850814e2457a762',
                             0x418be0, 0x418bf4, 96, STAGE2)
            self.targets.update(_Mem_FatalOutOfMemory=FATAL, _Color_GenerateTransparencyTable=GENERATE)
            self.bindings.update(_g_pRaceTextureRawBuffer=RAW, _g_raceMemoryBytesAllocated=BYTES, _g_pShadeTable=SHADE,
                                 _g_pLisaTransparencyLUT=LISA_TABLE, _g_pLisaShadeTable=LISA_SHADE)
        assert self.image[BYTES-BASE:BYTES-BASE+4] == words(0)

    def observe(self, code, mode, index, amount):
        e = self.mapped((), code)
        e.mem_map(PLACEMENTS, 8192)
        e.mem_write(PLACEMENTS, b'Z' * 8192)
        for addr in self.bindings.values():
            e.mem_write(addr, words(0xdead0000 | (addr & 0xffff)))
        e.mem_write(POOL, words(17))
        e.mem_write(BYTES, words(amount))
        e.mem_write(SHADE, words(0x710333))
        e.mem_write(LOOKUP, words(0x710444))
        e.mem_write(PLC, words(PLACEMENTS))
        e.mem_write(PLACEMENTS, words(index))
        e.mem_write(PLACEMENTS+512, words(2))
        for i in range(12):
            packed = (0xabcdef12 + i * 0x7654321 + amount) & 0xffffffff
            e.mem_write(PLACEMENTS+8+20*i, words(packed))
            e.mem_write(PLACEMENTS+520+20*i, words(~packed))
        if mode == 'invalid':
            e.mem_write(PLC, words(0))
        if mode == 'cut':
            e.mem_write(PLC, words(BUFFER+4088))
            e.mem_write(BUFFER+4088, words(1))
        events, calls = [], []

        def external(uc, pc, size, data):
            n = {CREATE: 1, CALLOC: 2, GENERATE: 1}.get(pc, 0)
            sp = uc.reg_read(UC_X86_REG_ESP)
            args = tuple(read_word(uc, sp + 4 + j*4) for j in range(n))
            result = 0x753159ab
            if pc == CREATE:
                result = index
            elif pc == CALLOC:
                result = BUFFER
                if self.entry == STAGE:
                    if args[1] == 488000:
                        result = 0 if mode in ('screen', 'both') else 0x720000
                        if mode == 'reload':
                            uc.mem_write(POOL, words(19))
                    elif mode in ('players', 'both'):
                        result = 0
                elif self.entry == LUT:
                    result = index
                else:
                    result = {'null': 0, 'alias': PLACEMENTS+8, 'count': PLACEMENTS,
                              'odd': BUFFER+3, 'last': BUFFER+4092, 'partial': BUFFER+4088,
                              'redirect-table': DEST, 'redirect-plc': PLC}.get(mode, BUFFER)
                    if mode == 'redirect':
                        uc.mem_write(PLC, words(PLACEMENTS+512))
                    if mode == 'shrink':
                        uc.mem_write(PLACEMENTS, words(0))
            elif pc == FATAL and mode == 'recover':
                uc.mem_write(RAW, words(0x710083))
            elif pc == GENERATE and mode == 'reload':
                uc.mem_write(RAW, words(0x7100ab))
                uc.mem_write(SHADE, words(0x7100cd))
            elif pc == SETTINGS and mode == 'reload':
                uc.mem_write(SPLIT, words(2))
            calls.append((pc, args))
            events.append(('call', pc, args, result))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0xbbbbbbbb)
            uc.reg_write(UC_X86_REG_EDX, 0xcccccccc)

        def memory(uc, kind, addr, size, value, op):
            assert size == 4
            events.append((op, addr, read_word(uc, addr) if op == 'r' else value & 0xffffffff))

        for pc in self.targets.values():
            e.mem_write(pc, bytes([0xc3]))
            e.hook_add(UC_HOOK_CODE, external, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, memory, op, begin=BASE, end=BUFFER+4095)
        faults = execute(e, self.entry if code is None else CANDIDATE)
        if code is None:
            if self.entry == STAGE:
                pool = index & 0xffffffff
                second = 19 if mode == 'reload' else pool
                assert calls[:3] == [(CREATE, (0,)), (CALLOC, (pool, 488000)), (CALLOC, (second, 836))]
                assert calls[3:] == ([(FATAL, ())] if mode in ('players', 'both') else []) + [
                    (SETTINGS, ()), (ASSETS, ())]
                assert read_word(e, BYTES) == (amount + 836) & 0xffffffff
                assert read_word(e, SPLIT) == (2 if mode == 'reload' else 0)
            elif self.entry == LUT:
                raw = 0x710083 if not index and mode == 'recover' else index
                aligned = (raw + 65535) & 0xffff0000
                assert calls == [(CALLOC, (17, 131072))] + ([(FATAL, ())] if not index else []) + [
                    (GENERATE, (aligned,))]
                assert read_word(e, BYTES) == (amount + 131072) & 0xffffffff
                assert read_word(e, LISA_TABLE) == (0x7100ab if mode == 'reload' else aligned)
            else:
                if mode not in ('invalid', 'cut'):
                    assert calls == [(CALLOC, (17, index*12 & 0xffffffff))]
                if mode in ('invalid', 'cut', 'null', 'last', 'partial', 'redirect-table', 'redirect-plc'):
                    assert len(faults) == 1
                else:
                    assert not faults
                if mode == 'alias':
                    assert read_word(e, PLACEMENTS+8) == ((0xabcdef12 + amount) >> 12) & 15
        return dict(final=dict(calls=calls, faults=faults, heap=digest(e.mem_read(PLACEMENTS, 8192)),
                               live=[read_word(e, a) for a in self.bindings.values()]),
                    accesses=events)

    def compare(self, variants):
        if self.entry == STAGE:
            cases = [(mode, pool, amount) for mode in ('success', 'reload', 'screen', 'players', 'both')
                     for pool, amount in ((0, 0), (8, 0x7fffffff), (-1, -1), (1, 0xfffffcbc))]
        elif self.entry == LUT:
            cases = [(mode, raw, n) for raw in (0, 1, 0x710000, 0x710001, 0x71ffff, 0xffff0001, 0xffffffff)
                     for mode in ('normal', 'reload') for n in (0, 0x7fffffff, 0xfffffff0)]
            cases.append(('recover', 0, -1))
        else:
            cases = [('normal', n, i*0x12345678) for n in (-1, -0x80000000, 0, 1, 2, 9) for i in range(4)]
            cases.extend((m, 2, 0) for m in ('invalid', 'cut', 'null', 'alias', 'odd', 'last', 'partial',
                                             'redirect-table', 'redirect-plc', 'redirect', 'shrink'))
            cases.extend([('count', 2, 0x20ee), ('shrink', 0x7fffffff, 0)])
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
