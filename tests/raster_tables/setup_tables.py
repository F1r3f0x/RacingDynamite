"""Compare the old private inputs with the C parameters at each boundary."""
import struct

import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_ESI, UC_X86_REG_ESP)

from lisa_command_tables import CALLBACKS
from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words
from vendor_runtime import game_map

MENU, BRIDGE, TABLES, LIST = 0x402be0, 0x43e6a0, 0x44f070, 0x4abe6c
WIDTH, HEIGHT, ROWS, RECIP = 0x49ca3c, 0x49ca40, 0x49ca44, 0x49d3a8
ROOT = '_Lisa_InitRasterizerTables'
RACE = '_Lisa_InitRasterizerBridge'
FRONT = '_Menu_InitRasterizer'
STEPS = {CALLBACKS[0]: 0x4b3cd6, CALLBACKS[1]: 0x4ba41c, CALLBACKS[7]: 0x4afd80}
ORIGINAL = (0x451730, 0x45498c, 0x450684, 0x452ebc, 0x44ff20, 0x452770, 0x452010, 0x44f1e4, 0x453c33)
DIMENSIONS = ((320, 200), (640, 480), (800, 600), (1400, 600), (1401, 599),
              (1, 601), (0, 0), (-1, -2), (-0x80000000, -0x80000000),
              (0x7fffffff, 1), (1, 0x7fffffff), (-0x12345678, 0))


def inputs(uc, cdecl):
    if cdecl:
        return struct.unpack('<3I', uc.mem_read(uc.reg_read(UC_X86_REG_ESP)+4, 12))
    return tuple(uc.reg_read(r) for r in (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ESI))


class Initializer(OriginalImage):
    def __init__(self, root, symbol):
        caller = MENU if symbol == FRONT else BRIDGE
        h = ('37592fa9bbdb9645c1bdfa7eef5d8eda42a6f0ce146facdf652c2b0aae9b255a' if symbol == FRONT else
             'd8f59ea6172881449acd8aec910aeb5eaee078c7f9640b569ba3197ce3cbe952')
        super().__init__(root, TABLES, 121, 'c7271e8c8013c7f263c67bfbfa4962bcceb32942cf41a1a7d3d5c66065963941',
                         caller, caller+14, 27, h)
        assert self.image[LIST-BASE:LIST-BASE+40] == words(*ORIGINAL, 0)
        self.symbol = symbol
        self.targets, self.bindings = {}, {}
        if symbol in STEPS:
            self.bindings['_g_lisaWidthSteps' + symbol[-1]] = STEPS[symbol]
        elif symbol == ROOT:
            self.bindings = dict(_g_lisaRasterizerWidth=WIDTH, _g_lisaRasterizerHeight=HEIGHT,
                                 _g_lisaRowOffsets=ROWS, _g_lisaReciprocalTable=RECIP,
                                 _g_lisaRasterizerCallbacks=LIST)
        else:
            assert symbol in (FRONT, RACE)
            self.targets[ROOT] = TABLES

    def linked_body(self, raw):
        return bind_body(Coff(raw).function(self.symbol), CANDIDATE, self.targets, self.bindings)

    def verify_link(self, exe, map_file, obj):
        pe = pefile.PE(str(exe), fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        addr = {n: v['address'] for n, v in game_map(map_file.read_text()).items()}
        start = addr[self.symbol]
        table = addr['_g_lisaRasterizerCallbacks']
        assert pe.get_data(table-base, 40) == words(*(addr[s] for s in CALLBACKS), 0)
        expected = bind_body(obj.function(self.symbol), start, {s: addr[s] for s in self.targets},
                             {s: addr[s] for s in self.bindings})
        assert pe.get_data(start-base, len(expected)) == expected
        return dict(entry=start, table=table)

    def wrapper(self, code, args, result):
        e = self.mapped(args, code)
        calls = []
        e.mem_write(TABLES, bytes([0xc3]))

        def dispatch(uc, pc, size, data):
            calls.append(inputs(uc, code is not None))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x87654321)
            uc.reg_write(UC_X86_REG_EDX, 0x23456789)

        e.hook_add(UC_HOOK_CODE, dispatch, begin=TABLES, end=TABLES)
        assert not execute(e, CANDIDATE if code else self.call-14, args)
        output = e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert calls == [tuple(v & 0xffffffff for v in args)] and output == 1
        return dict(final=dict(forwarded=calls, result=output), accesses=calls)

    def steps(self, code, args):
        e = self.mapped(args, code)
        at = STEPS[self.symbol]
        e.mem_write(at-4, b'Z' * 16)
        trace = []
        entry = CANDIDATE
        if not code and (args[0] > 1400 or args[1] > 600):
            # Probe the wrap outside the caller's signed gate directly.
            e.reg_write(UC_X86_REG_EAX, args[0])
            entry = ORIGINAL[CALLBACKS.index(self.symbol)]
        elif not code:
            entry = BRIDGE
            # The original register callback is reached from its actual loop.
            e.mem_write(LIST, words(ORIGINAL[CALLBACKS.index(self.symbol)], 0))
        def write(uc, kind, addr, size, value, data):
            trace.append((addr, size, value & 0xffffffff))
        e.hook_add(UC_HOOK_MEM_WRITE, write, begin=0x4abe94, end=BASE+self.size-1)
        assert not execute(e, entry, args)
        if not code:
            assert e.mem_read(at, 8) == words(args[0]+1, 1-args[0])
            assert [event[0] for event in trace] == [at, at+4]
        return dict(final=dict(pair=e.mem_read(at-4, 16).hex()), accesses=trace)

    def tables(self, code, args, mode):
        e = self.mapped(args, code)
        limit = RECIP + 15002*4
        e.mem_write(WIDTH-4, b'Z' * (limit-WIDTH+8))
        if mode == 'empty':
            e.mem_write(LIST, words(0))
        events = bytearray()
        calls, result = [], []

        def access(uc, kind, addr, size, value, op):
            assert size == 4
            events.extend(words(op, addr, value if op else read_word(uc, addr)))

        def callback(uc, pc, size, data):
            received = inputs(uc, code is not None)
            calls.append((pc, received))
            events.extend(words(2, pc, *received))
            if mode == 'change' and len(calls) == 1:
                uc.mem_write(WIDTH, words(777))
                uc.mem_write(LIST+4, words(ORIGINAL[8], 0))
            uc.reg_write(UC_X86_REG_EAX, 0x13572468)
            uc.reg_write(UC_X86_REG_ECX, 0xfff12345)
            uc.reg_write(UC_X86_REG_EDX, 0xabcdef01)

        def returned(uc, pc, size, data):
            result.append(uc.reg_read(UC_X86_REG_EAX))

        for pc in ORIGINAL:
            e.mem_write(pc, bytes([0xc3]))
            e.hook_add(UC_HOOK_CODE, callback, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 0), (UC_HOOK_MEM_WRITE, 1)):
            e.hook_add(hook, access, op, begin=WIDTH-4, end=LIST+39)
        e.hook_add(UC_HOOK_CODE, returned, begin=BRIDGE+19, end=BRIDGE+19)
        assert not execute(e, CANDIDATE if code else BRIDGE, args)
        if code:
            result.append(e.reg_read(UC_X86_REG_EAX))
        else:
            w, h, _ = args
            if w > 1400 or h > 600:
                assert result == [0xffffffff] and not events
            else:
                assert result == [0]
                order = {'change': (ORIGINAL[0], ORIGINAL[8]), 'empty': ()}.get(mode, ORIGINAL)
                assert calls == [(pc, tuple(v & 0xffffffff for v in args)) for pc in order]
                assert e.mem_read(ROWS, 2400) == words(*(w*i for i in range(600)))
                assert e.mem_read(RECIP, 60008) == words(*(65536//i-1 for i in range(1, 15003)))
        return dict(final=dict(calls=calls, result=result, state=digest(e.mem_read(WIDTH-4, LIST+44-WIDTH))),
                    accesses=dict(bytes=len(events), sha256=digest(events)))

    def compare(self, variants):
        inputs = [(w, h, i*0x12345679) for i, (w, h) in enumerate(DIMENSIONS)]
        if self.symbol in STEPS:
            run = self.steps
            cases = [(args,) for args in inputs]
        elif self.symbol == ROOT:
            run = self.tables
            cases = [(args, 'normal') for args in inputs] + [((320, 200, -1), m) for m in ('empty', 'change')]
        else:
            run = self.wrapper
            cases = [(args, r) for args in inputs for r in (0, -1, 0x55555555)]
        return [row('-'.join(map(str, args)), run(None, *args),
                    {k: run(body, *args) for k, body in variants.items()}) for args in cases]
