"""Drive the Windows audio callback with controlled DirectSound buffer methods."""
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_HOOK_INTR
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from table_init.contract import (BASE, CANDIDATE, OriginalImage, STACK, STOP, digest,
                                 execute, read_word, row, words)

LOCK, UNLOCK, CALLBACK = 0x467510, 0x4677f0, 0x457890
PLAYING, INITIALIZED = 0x4bad48, 0x4bad4c
LEAD, TARGET, WRITE, FIRST, SECOND, MODE, ERROR, NEXT, PLAY = range(0x520418, 0x52043c, 4)
N1, N2, ALIGN, SIZE = range(0x52043c, 0x52044c, 4)
SAMPLES, PRIMARY, SECONDARY, INFO = 0x63c62c, 0x63c660, 0x63c640, 0x63c650
COMMON = dict(_g_dsInitialized=INITIALIZED, _g_dsUsePrimaryOnly=MODE, _g_dsNextWriteOffset=NEXT,
              _g_dsLockPtr1=FIRST, _g_dsLockPtr2=SECOND, _g_dsLockBytes1=N1, _g_dsLockBytes2=N2,
              _g_dsSamplesPerTick=SAMPLES, _g_dsBlockAlign=ALIGN, _g_dsBufferByteSize=SIZE,
              _g_dsPrimaryBuffer=PRIMARY, _g_dsSecondaryBuffer=SECONDARY)
LOCK_DATA = dict(COMMON, _g_dsIsPlaying=PLAYING, _g_dsPlayCursor=PLAY, _g_dsWriteCursor=WRITE,
                 _g_dsLastError=ERROR, _g_dsLockInfo=INFO, _g_dsLeadBytes=LEAD, _g_dsTargetCursor=TARGET)
PAGE, VTABLE, METHODS = 0x710000, 0x710080, 0x711000
P, S, ALT = PAGE, PAGE + 4, PAGE + 8
A, B = PAGE + 512, PAGE + 640
SLOTS = {4: ('position', 3), 11: ('lock', 8), 12: ('play', 4), 19: ('unlock', 5), 20: ('restore', 1)}
LOST = 0x88780096


class BufferOracle(OriginalImage):
    def __init__(self, root, lock):
        self.lock = lock
        self.bindings = LOCK_DATA if lock else COMMON
        self.entry = LOCK if lock else UNLOCK
        size, call, sha = ((727, 0x4578a5, '1833da35c07b22a722402bf81cdca2ca891b2fdc53541ca444e1df7c7d74dcc5')
                           if lock else (179, 0x4578bc, '0abf8767fbb2f97ec2a6656b7dda791a71e71f1c058f38bafb978d108f8d2c2d'))
        super().__init__(root, self.entry, size, sha, CALLBACK, call, 64,
                         '4220ca93d19cf045f4f5ba9065d1d19848e34106d3fe086ca54341d8d56c5bb3')
        assert self.image[0x578c1:0x578c6] == b'\xe8' + words(LOCK - 0x4578c6)
        for start, size in ((PLAYING, 8), (LEAD, 52), (SAMPLES, 56)):
            assert self.image[start - BASE:start - BASE + size] == bytes(size)

    def observe(self, code, mode, primary=1, cursor=0, play=4):
        caller = mode.startswith('callback')
        e = self.mapped((), code, caller)
        if caller and self.lock and code is not None:
            e.mem_write(0x4578c2, words(CANDIDATE - 0x4578c6))
        e.mem_map((STACK & ~4095) - 4096, 4096)
        e.mem_map(PAGE, 8192)
        e.mem_write(PAGE, words(VTABLE, VTABLE, VTABLE))
        for slot in SLOTS:
            e.mem_write(VTABLE + slot * 4, words(METHODS + slot * 4))
        active = PRIMARY if primary == 1 else SECONDARY
        e.mem_write(PRIMARY, words(P))
        e.mem_write(SECONDARY, words(S))
        if mode == 'null':
            e.mem_write(active, words(0))
        e.mem_write(0x4ba7a4, words(1))
        e.mem_write(0x50ed40, words(0))
        init = {'off': 0, 'other': 2}.get(mode, 1)
        e.mem_write(PLAYING, words(int(mode == 'playing'), init))
        e.mem_write(MODE, words(primary))
        e.mem_write(LEAD, words(4))
        e.mem_write(NEXT, words(cursor))
        e.mem_write(FIRST, words(A, B))
        e.mem_write(N1, words(4, 4, 2, 32))
        tick = {'many': 57, 'overflow': 0x40000001, 'negative': -3}.get(mode, 4)
        e.mem_write(SAMPLES, words(tick))
        e.mem_write(0x520408, words(16))
        e.mem_write(A, b'\x77' * 8)
        e.mem_write(B, b'\x77' * 8)
        trace, calls = [], []
        divides = []
        size_reads = 0

        def method(uc, address, size, data):
            name, argc = SLOTS[(address - METHODS) // 4]
            sp = uc.reg_read(UC_X86_REG_ESP)
            args = struct.unpack('<' + 'I' * argc, uc.mem_read(sp + 4, argc * 4))
            calls.append(name)
            trace.append((name, *args))
            status = -1
            if name == 'position':
                uc.mem_write(args[1], words(play))
                uc.mem_write(args[2], words(99))
                if mode == 'replace':
                    uc.mem_write(MODE, words(1 - primary))
                    uc.mem_write(active, words(ALT))
            if name == 'lock':
                status = {'lost': LOST, 'failed': -1, 'callback-lost': LOST}.get(mode, 0)
                if caller and calls.count('lock') > (2 if mode == 'callback-twice' else 1):
                    status = -1
                if not status:
                    for cell, value in zip(args[3:7], (A, 5, B, 4)):
                        uc.mem_write(cell, words(value))
                    if mode == 'divide':
                        uc.mem_write(ALIGN, words(0))
            if name == 'restore':
                uc.mem_write(active, words(ALT))
            if name == 'unlock' and mode == 'change':
                uc.mem_write(SAMPLES, words(15))
                uc.mem_write(ALIGN, words(3))
                uc.mem_write(NEXT, words(24))
            uc.reg_write(UC_X86_REG_EAX, status & 0xffffffff)
            uc.reg_write(UC_X86_REG_ESP, sp + 4 + argc * 4)
            uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

        def access(uc, kind, address, size, value, op):
            nonlocal size_reads
            if not (PAGE <= address < METHODS or LEAD <= address <= SIZE or PLAYING <= address <= INITIALIZED
                    or SAMPLES <= address <= PRIMARY):
                return
            if op == 'read':
                if address == SIZE:
                    size_reads += 1
                    if mode == 'shrink' and size_reads == 2:
                        uc.mem_write(SIZE, words(20))
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value & ((1 << (8 * size)) - 1)))

        def interrupt(uc, vector, data):
            assert vector == 0
            divides.append(vector)
            uc.emu_stop()

        e.hook_add(UC_HOOK_CODE, method, begin=METHODS, end=METHODS + 100)
        e.hook_add(UC_HOOK_MEM_READ, access, 'read')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'write')
        e.hook_add(UC_HOOK_INTR, interrupt)
        entry = CALLBACK if caller else self.entry if code is None else CANDIDATE
        if mode == 'divide':
            e.emu_start(entry, STOP, count=10000)
            assert divides
            faults = []
        else:
            faults = execute(e, entry)
        result = None if faults or divides else e.reg_read(UC_X86_REG_EAX)
        if code is None:
            assert bool(faults) == (mode == 'null')
            if mode == 'callback':
                assert calls == ['play', 'position', 'lock', 'unlock', 'position']
                assert e.mem_read(A, 4) == e.mem_read(B, 4) == words(0x80008000)
                assert read_word(e, NEXT) == 8 and result == 1
            if mode == 'callback-twice':
                assert calls == ['play', 'position', 'lock', 'unlock', 'position', 'lock', 'unlock', 'position']
                assert read_word(e, NEXT) == 16 and result == 1
            if mode == 'shrink':
                assert size_reads == 5 and read_word(e, NEXT) == 8
            if mode in ('lost', 'callback-lost'):
                assert calls[-2:] == ['restore', 'play'] and trace[-1][1] == ALT
            if mode == 'window':
                start = (play + 4) % 32
                assert bool(result) == ((cursor - start) % 32 >= 8)
            if not self.lock and init == 1 and not caller and not faults:
                assert calls == ['unlock'] and result == 0
                if mode == 'change':
                    assert read_word(e, NEXT) == 5
        return dict(final=dict(faults=faults, divides=divides, result=result, calls=calls,
                               globals=e.mem_read(PLAYING, 8).hex(), cursors=e.mem_read(LEAD, 52).hex(),
                               spans=e.mem_read(SAMPLES, 56).hex(), arena=digest(e.mem_read(PAGE, 4096))),
                    accesses=trace)

    def compare(self, variants):
        cases = [('off',), ('other',), ('null',), ('negative',), ('overflow',), ('plain', 2)]
        for primary in (0, 1):
            cases += [('callback', primary), ('callback-lost', primary), ('callback-twice', primary, 0, 12)]
            if self.lock:
                cases += [(mode, primary) for mode in ('playing', 'replace', 'lost', 'failed', 'divide')]
                cases += [('window', primary, cursor, play) for play in (4, 24, 28)
                          for cursor in (0, 3, 4, 7, 8, 15, 16, 27, 28, 31)]
            else:
                cases += [(mode, primary) for mode in ('change', 'many')]
                cases += [('shrink', primary, 80)]
                cases += [('plain', primary, cursor) for cursor in (0, 23, 24, 25, 31, 32, 0x7fffffff)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {key: self.observe(code, *args) for key, code in variants.items()})
                for args in cases]
