"""Verify draw-list triangle publication and request pointer lifetimes."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

SUBMIT, DRAW, RASTER = 0x4572c0, 0x457250, 0x45d8a0
SUBMIT_SHA = 'a116b31c386c034e36c50180e8d4bf76dcde6d08064b825d0c5880373880e8de'
DRAW_SHA = '12d36bd728eefff1bcccf08ecd1e7a52c39ef5d1ce833f2baeee78a7ae52b50d'
ACTIVE, PACKET, STRIDE = 0x50ebfc, 0x4ba718, 0x4ba704
LIST, BATCH, VERTEX, ATTR, END = 0x710000, 0x710080, 0x710200, 0x710300, 0x711000


class SubmitOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, SUBMIT, 173, SUBMIT_SHA, DRAW, 0x45727e, 96, DRAW_SHA)
        assert self.image[STRIDE - BASE:STRIDE + 4 - BASE] == words(4)
        assert self.image[PACKET - BASE:PACKET + 56 - BASE] == words(18, *([0] * 13))
        assert self.image[ACTIVE - BASE:ACTIVE + 4 - BASE] == words(0)
        self.targets = dict(_Gfx_RasterizeWorkspaceATriangle=RASTER)
        self.bindings = dict(_g_activeSpriteRequest=ACTIVE, _g_triangleWorkspacePacket=PACKET)

    def observe(self, code, mode, index=0):
        caller = mode.startswith('draw')
        args = (LIST,) if caller else ()
        e = self.mapped(args, code, caller)
        e.mem_map(LIST, END - LIST)
        e.mem_write(LIST, words(9, BATCH, 0, 0))
        e.mem_write(VERTEX, words(*range(11, 23)))
        e.mem_write(ATTR, words(*range(31, 47)))
        slots = [VERTEX, VERTEX + 8, VERTEX + 16, ATTR]
        other = [VERTEX + 24, VERTEX + 32, VERTEX + 40, ATTR + 32]
        request = BATCH
        if mode == 'short':
            slots[index // 2] = END - 4 * (index % 2)
        if mode == 'attributes':
            slots[3] = END - 4 * index
        if mode == 'missing':
            request = END - 4 * index
            slots = slots[:index]
        if mode == 'alias-uv':
            # First UV store replaces the pointer used for the remaining fields.
            request = PACKET + 16
            e.mem_write(ATTR + 8, words(ATTR + 32))
        if mode == 'alias-xy':
            request = PACKET + 4
            e.mem_write(VERTEX, words(VERTEX + 24))
            e.mem_write(VERTEX + 28, words(VERTEX + 8))
            e.mem_write(VERTEX + 8, words(VERTEX + 16, ATTR))
        if mode == 'packet-data':
            slots[3] = PACKET
        if mode == 'offset':
            slots = [address + index for address in slots]
        if mode == 'draw-empty':
            slots = [0]
        if slots:
            e.mem_write(request, words(*slots))
        e.mem_write(BATCH + 64, words(*other))
        if mode == 'draw-two':
            e.mem_write(BATCH + 16, words(*other))
        if mode == 'draw-groups':
            e.mem_write(LIST, words(9, BATCH, 0, 10, BATCH + 64, 0, 0))
        if not caller:
            e.mem_write(ACTIVE, words(request))
        trace, calls = [], []

        def raster(uc, pc, length, data):
            sp = uc.reg_read(UC_X86_REG_ESP)
            arg = read_word(uc, sp + 4)
            packet = struct.unpack('<14I', uc.mem_read(arg, 56))
            calls.append(packet)
            trace.append(('raster', arg, packet))
            if mode == 'draw-redirect':
                uc.mem_write(ACTIVE, words(BATCH + 52))
                uc.mem_write(STRIDE, words(7))
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = read_word(uc, address)
            trace.append((op, address, size, value & 0xffffffff))
            if op == 'write' and address == PACKET + 4 * index:
                if mode == 'replace-root':
                    uc.mem_write(ACTIVE, words(BATCH + 64))
                if mode == 'replace-slot':
                    uc.mem_write(BATCH, words(*other))

        for lo, hi in ((ACTIVE, ACTIVE + 3), (STRIDE, PACKET + 55), (LIST, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=lo, end=hi)
        e.hook_add(UC_HOOK_CODE, raster, begin=RASTER, end=RASTER)
        start = DRAW if caller else SUBMIT if code is None else CANDIDATE
        faults = execute(e, start, args)
        result = e.reg_read(UC_X86_REG_EAX) if caller and not faults else None
        active = read_word(e, ACTIVE)
        if code is None:
            writes = [t[1] for t in trace if t[0] == 'write' and PACKET <= t[1] < PACKET + 56]
            if mode in ('short', 'attributes', 'missing'):
                assert faults and not calls
                count = dict(short=index, attributes=6 + max(0, index - 2), missing=index * 2)[mode]
                assert writes == [PACKET + i * 4 for i in range(1, count + 1)]
            else:
                assert not faults
                assert writes == [PACKET + i * 4 for i in range(1, 14)] * len(calls)
                if caller:
                    assert result == 1
                    cursors = {'draw-empty': 0, 'draw-two': 32, 'draw-groups': 80, 'draw-redirect': 80}
                    assert active == BATCH + cursors.get(mode, 16)
                if mode in ('normal', 'draw', 'draw-two', 'draw-groups', 'draw-redirect'):
                    assert calls[0] == (18, 11, 12, 13, 14, 15, 16, 33, 34, 35, 36, 37, 38, 31)
                if mode in ('draw-two', 'draw-groups'):
                    assert calls[1] == (18, 17, 18, 19, 20, 21, 22, 41, 42, 43, 44, 45, 46, 39)
                if mode == 'alias-uv':
                    assert calls[0][7:] == (ATTR + 32, 42, 43, 44, 45, 46, 39)
                if mode == 'replace-root':
                    assert calls[0][1:5] == (11, 12, 13, 14)
                    assert calls[0][5] == (21 if index <= 4 else 15)
                    assert calls[0][13] == (39 if index <= 6 else 31)
        return dict(final=dict(faults=faults, result=result, calls=calls, active=active,
                               state=digest(e.mem_read(STRIDE, PACKET + 56 - STRIDE)),
                               inputs=digest(e.mem_read(LIST, END - LIST))), accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('normal', 'draw', 'draw-empty', 'draw-two', 'draw-groups',
                                      'draw-redirect', 'alias-uv', 'alias-xy', 'packet-data')]
        cases += [('offset', i) for i in range(1, 4)]
        for mode, count in (('short', 6), ('attributes', 8), ('missing', 4)):
            cases += [(mode, i) for i in range(count)]
        for mode in ('replace-root', 'replace-slot'):
            cases += [(mode, i) for i in range(1, 13)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]


DISPATCH, SLOT, CALLBACK = 0x456d10, 0x50ebb8, 0x4572b0
DISPATCH_SHA = '12a4a53eb2752ffee638c4a6ad965e4e19bf62d9f28382d673ed854136bc9e0b'


class WalkOracle(SubmitOracle):
    def __init__(self, root):
        super().__init__(root)
        assert digest(self.image[DISPATCH - BASE:DISPATCH + 15 - BASE]) == DISPATCH_SHA
        assert self.image[0x56e9c:0x56ea6] == bytes.fromhex('c705') + words(SLOT, DRAW)
        self.targets = dict(_Gfx_SubmitDrawListTriangleRequest=SUBMIT, _Gfx_SpriteDrawListCallback=CALLBACK)
        self.bindings = dict(_g_activeSpriteRequest=ACTIVE, _g_triangleDrawListStride=STRIDE)

    def observe(self, code, mode, count=1):
        e = self.mapped((LIST,), code)
        e.mem_map(LIST, END - LIST)
        e.mem_write(SLOT, words(DRAW if code is None else CANDIDATE))
        e.mem_write(ACTIVE, words(0xabcdef))
        e.mem_write(LIST, words(9, BATCH, 0, 0))
        if mode == 'empty':
            e.mem_write(LIST, words(0))
        if mode == 'headers':
            e.mem_write(LIST, words(7, 0, 9, 0, 0))
        if mode == 'groups':
            e.mem_write(LIST, words(1, BATCH, BATCH + 64, 0, -1, BATCH, 0, 0))
            e.mem_write(BATCH + 64, words(1))
        if mode == 'fault':
            e.mem_write(LIST, words(9, BATCH, END, 0, 0))
        if mode == 'stride':
            e.mem_write(STRIDE, words(count))
        for i in range(count if mode == 'many' else 1):
            e.mem_write(BATCH + i * 16, words(1))
        if mode == 'no-records':
            e.mem_write(BATCH, words(0))
        if mode == 'reverse':
            e.mem_write(STRIDE, words(-4))
        trace, headers, requests = [], [], []

        def callback(uc, pc, size, data):
            header = read_word(uc, uc.reg_read(UC_X86_REG_ESP) + 4)
            headers.append(header)
            trace.append(('callback', header))
            if mode == 'replace-list':
                uc.mem_write(LIST + 4, words(BATCH + 48))

        def submit(uc, pc, size, data):
            current = read_word(uc, ACTIVE)
            requests.append(current)
            trace.append(('submit', current))
            if mode == 'redirect':
                uc.mem_write(ACTIVE, words(BATCH + 48))
                uc.mem_write(STRIDE, words(7))
            if mode == 'more' and len(requests) == 1:
                uc.mem_write(BATCH + 16, words(1))
            sp = uc.reg_read(UC_X86_REG_ESP)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
            uc.reg_write(UC_X86_REG_ESP, sp + 4)

        def access(uc, kind, address, size, value, op):
            if op == 'read':
                value = read_word(uc, address)
            trace.append((op, address, size, value & 0xffffffff))

        for lo, hi in ((ACTIVE, ACTIVE + 3), (STRIDE, STRIDE + 3), (LIST, END - 1)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=lo, end=hi)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=lo, end=hi)
        e.hook_add(UC_HOOK_CODE, callback, begin=CALLBACK, end=CALLBACK)
        e.hook_add(UC_HOOK_CODE, submit, begin=SUBMIT, end=SUBMIT)
        faults = execute(e, DISPATCH, (LIST,))
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        active = read_word(e, ACTIVE)
        if code is None:
            if mode == 'fault':
                assert faults and active == END and requests == [BATCH]
            else:
                assert result == 1
                if mode in ('empty', 'headers'):
                    assert active == 0xabcdef and not requests
                    assert headers == ([] if mode == 'empty' else [7, 9])
                elif mode == 'groups':
                    assert headers == [1, 0xffffffff] and requests == [BATCH, BATCH + 64, BATCH]
                elif mode in ('more', 'many'):
                    n = 2 if mode == 'more' else count
                    assert requests == [BATCH + 16 * i for i in range(n)]
                    assert active == BATCH + 16 * n
                elif mode == 'stride':
                    assert active == (BATCH + 4 * count) & 0xffffffff
                else:
                    offset = {'reverse': -16, 'no-records': 0, 'replace-list': 48, 'redirect': 76}
                    assert active == BATCH + offset[mode]
        return dict(final=dict(faults=faults, result=result, active=active, headers=headers,
                               requests=requests, inputs=digest(e.mem_read(LIST, END - LIST))),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('empty', 'headers', 'groups', 'more', 'no-records',
                                      'reverse', 'replace-list', 'redirect', 'fault')]
        cases += [('many', n) for n in (1, 2, 3, 17, 32)]
        cases += [('stride', n) for n in (1, 2, 3, 4, 5, 16, 0x40000004, 0x80000003)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
