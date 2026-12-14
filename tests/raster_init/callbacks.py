"""Trace five private callbacks through the original rasterizer's writable list."""
import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

from lisa_command_tables import CALLBACKS, TABLE
from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import (BASE, CANDIDATE, MALLOC, OriginalImage, digest,
                                 execute, read_word, row, words)
from vendor_runtime import game_map

BRIDGE, LOOP, SLOTS = 0x43e6a0, 0x44f070, 0x4abe6c
ADDRESSES = (0x451730, 0x45498c, 0x450684, 0x452ebc, 0x44ff20, 0x452770, 0x452010, 0x44f1e4, 0x453c33)
RECIP, A, B = 0x49d3a8, 0x4afdec, 0x4b630c
GUARD, FIRST, SECOND = 0x4b3ce4, 0x63b51c, 0x63b518
SPAN, DISPATCH = 0x4559a8, 0x63b520
ROWS = '_Lisa_DrawOpaqueSpanRows'
WORK = dict(_g_lisaRasterizerWorkspaceAllocated=GUARD,
            _g_lisaRasterizerWorkspaceA=FIRST, _g_lisaRasterizerWorkspaceB=SECOND)
ORIGINAL_ROWS = dict(_g_lisaOpaqueTexturePage=0x4ba5bc, _g_lisaOpaqueColumnStep=0x4ba5b4,
                     _g_lisaOpaqueFractionStep=0x4ba5b8, _g_lisaRasterizerDispatch=DISPATCH,
                     _g_lisaRasterizerWidth=0x49ca3c)


class CallbackOracle(OriginalImage):
    def __init__(self, root, symbol):
        super().__init__(root, LOOP, 121, 'c7271e8c8013c7f263c67bfbfa4962bcceb32942cf41a1a7d3d5c66065963941',
                         BRIDGE, 0x43e6ae, 27, 'd8f59ea6172881449acd8aec910aeb5eaee078c7f9640b569ba3197ce3cbe952')
        self.symbol = symbol
        self.slot = CALLBACKS.index(symbol)
        assert 2 <= self.slot <= 6
        assert self.image[SLOTS-BASE:SLOTS-BASE+40] == words(*ADDRESSES, 0)
        for address, size in ((A, 4), (B, 4), (GUARD, 4), (SECOND, 56)):
            assert self.image[address-BASE:address-BASE+size] == bytes(size)
        self.targets = {}
        if self.slot < 4:
            self.bindings = {'_g_lisaReciprocalTable': RECIP,
                             '_g_lisaReciprocalTableAddress' + symbol[-1]: A if self.slot == 2 else B}
        else:
            self.targets = {'_malloc': MALLOC}
            self.bindings = dict(WORK)
            if self.slot == 5:
                self.bindings.update(_Lisa_DrawOpaqueSpanRows=SPAN, _g_lisaRasterizerDispatch=DISPATCH)

    def linked_body(self, raw):
        return bind_body(Coff(raw).function(self.symbol), CANDIDATE, self.targets, self.bindings)

    def verify_link(self, image, map_path, obj):
        pe = pefile.PE(str(image), fast_load=True)
        symbols = game_map(map_path.read_text())
        addresses = {s: v['address'] for s, v in symbols.items()}
        base = pe.OPTIONAL_HEADER.ImageBase
        table = addresses[TABLE] - base + 92
        assert pe.get_data(table, 40) == words(*(addresses[s] for s in CALLBACKS), 0)
        assert pe.get_section_by_rva(table).Characteristics & 0x80000000
        for symbol, calls, data in ((self.symbol, self.targets, self.bindings), (ROWS, {}, ORIGINAL_ROWS)):
            body = obj.function(symbol)
            if symbol == ROWS:
                # While the consumer uses internal jumps, all eight offsets must
                # still enter the original loop after rebinding its global data.
                assert bind_body(body, SPAN, {}, data) == self.image[SPAN-BASE:SPAN-BASE+258]
            start = addresses[symbol]
            linked = bind_body(body, start, {s: addresses[s] for s in calls}, {s: addresses[s] for s in data})
            assert pe.get_data(start-base, len(linked)) == linked
        if self.targets:
            assert symbols['_malloc']['owner'].lower() == 'libc:malloc.obj'
        return dict(slot=self.slot, callback=addresses[self.symbol], list_va=table+base)

    def observe(self, code, mode, guard, fail, width, height):
        args = (width, height, 0x8abc4321)
        e = self.mapped(args, code)
        e.reg_write(UC_X86_REG_FPCW, 0x037f)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        order = list(range(9)) if mode == 'full' else [self.slot, self.slot]
        e.mem_write(SLOTS, words(*(CANDIDATE if code and slot == self.slot else ADDRESSES[slot]
                                   for slot in order), 0))
        e.mem_write(GUARD, words(guard))
        e.mem_write(A, words(0xaaaaaaaa))
        e.mem_write(B, words(0xbbbbbbbb))
        e.mem_write(SECOND, words(*range(0xabc00000, 0xabc0000e)))
        trace, calls = [], []

        def allocate(uc, pc, size, data):
            n = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
            i = len(calls)
            result = 0 if fail & (1 << i) else 0x710000 + i * 8192
            calls.append(n)
            trace.append(('malloc', n, result, read_word(uc, FIRST), read_word(uc, SECOND), read_word(uc, GUARD)))
            if mode == 'interfere':
                uc.mem_write(GUARD, words(37))
                uc.mem_write(FIRST, words(77 + i))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0xabababab)
            uc.reg_write(UC_X86_REG_EDX, 0xcdcdcdcd)

        def access(uc, kind, addr, size, value, op):
            value = int.from_bytes(uc.mem_read(addr, size), 'little') if op == 'r' else value % (1 << (8*size))
            trace.append((op, addr, size, value))

        e.mem_write(MALLOC, bytes([0xc3]))
        e.hook_add(UC_HOOK_CODE, allocate, begin=MALLOC, end=MALLOC)
        # Skip the common reciprocal and row fills, compare shared state from
        # the first callback destination onwards, including the dispatch gap.
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=BASE, end=0x49ca3b)
            e.hook_add(hook, access, op, begin=0x4abe94, end=BASE+self.size-1)
        assert not execute(e, BRIDGE, args)
        assert e.reg_read(UC_X86_REG_EAX) == 1 and e.reg_read(UC_X86_REG_FPCW) == 0x037f
        if code is None:
            ran = width <= 1400 and height <= 600
            allocates = ran and (mode == 'full' or self.slot >= 4) and not guard
            assert calls == ([7208, 2408] if allocates else [])
            assert read_word(e, GUARD) == (1 if allocates else guard & 0xffffffff)
            if allocates:
                expected = 78 if mode == 'interfere' else (0 if fail & 1 else 0x710000)
                assert read_word(e, FIRST) == expected
                assert read_word(e, SECOND) == (0 if fail & 2 else 0x712000)
            if ran and self.slot < 4:
                assert read_word(e, (A, B)[self.slot-2]) == RECIP >> 2
            if ran and (mode == 'full' or self.slot == 5):
                assert e.mem_read(DISPATCH, 16) == words(0x455a89, 0x455a6c, 0x455a7e, 0x455a72)
                assert e.mem_read(DISPATCH+32, 16) == words(0x455a36, 0x455a02, 0x455a1e, 0x455a11)
            assert e.mem_read(DISPATCH+16, 16) == words(*range(0xabc00006, 0xabc0000a))
        return dict(final=dict(addresses=[read_word(e, a) for a in (A, B)], guard=read_word(e, GUARD),
                               workspace=e.mem_read(SECOND, 56).hex(), calls=calls,
                               globals=digest(e.mem_read(0x4abe94, 0x63b550-0x4abe94))),
                    accesses=trace)

    def compare(self, variants):
        cases = [('full', 0, fail, 320, 200) for fail in range(4)]
        cases.extend(('full', flag, 0, w, h) for flag, w, h in
                     ((-1, 1400, 600), (0, 1401, 1), (0, 1, 601), (0, -1, -2)))
        cases.extend(('twice', flag, 0, 0, 0) for flag in (0, 1, -1, 0x80000000, 0xabcdef00))
        if self.slot >= 4:
            cases.extend((m, 0, f, 640, 480) for m in ('twice', 'interfere') for f in range(4))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
