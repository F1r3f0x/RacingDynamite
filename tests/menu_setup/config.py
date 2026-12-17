"""Exercise all guarded menu visual groups, partial settings files and page graphs."""
from itertools import product
import json
import struct

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UcError
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG,
                              UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EFLAGS)
from table_init.contract import (BASE, STACK, STOP, CANDIDATE, PRESERVED, VALUES,
                                 OriginalImage, digest, row, words, read_word)
from memory_digest import memory_digest

CONFIG, ASSETS, DEFAULTS, PREVIEW = 0x404a60, 0x403e80, 0x40c810, 0x410930
CHECK, READ = 0x4576b0, 0x457420
SETTINGS, GUARDS, ROOT_PAGE, LOCALIZED = 0x4bf580, 0x4bfb18, 0x481868, 0x490788
CALLS = {'_Menu_InitDefaultSettings': DEFAULTS, '_Menu_InitVehiclePreview': PREVIEW,
         '_File_CheckReadable': CHECK, '_File_ReadAt': READ}
DATA = {
    '_g_SystemFonts': 0x552fd0,
    '_g_menuAudioEnabled': 0x4be874,
    '_g_menuConfigurationData': 0x47eae0,
    '_g_menuDefaultRecords': 0x47e590,
    '_g_menuItemPointers': 0x4be768,
    '_g_menuLocalizedPages': 0x4be8c8,
    '_g_menuPageRuntime': 0x4c4fc8,
    '_g_menuPersistentSettings': SETTINGS,
    '_g_menuResolutionMode': 0x4be730,
    '_g_menuResourceAcceptedKeys': 0x47de70,
    '_g_menuResourceCallbacks': 0x47df70,
    '_g_menuResourceGuards': GUARDS,
    '_g_menuResourceLocalizedItems': LOCALIZED,
    '_g_menuResourceRoutes': 0x4909e0,
    '_g_menuResourceTrackNames': 0x47dfa8,
    '_g_menuSettingsText': 0x47e940,
    '_g_menuStartupTables': 0x47dc30,
    '_g_nativeKeyboardPressEdges': 0x50e068,
}


def cases():
    for bit, enabled in product(range(48), (False, True)):
        yield dict(single=bit, enabled=enabled)
    for size, version in product((-1, 0, 1, 2, 3, 4, 5, 16, 264, 447, 1287, 1416, 1430, 1431),
                                 (30, 29, 0x1001e)):
        yield dict(length=size, version=version)
    for players, choice in product((-2147483648, -1, 0, 1, 4, 2147483647), repeat=2):
        yield dict(players=players, choice=choice, length=1431)
    for mode, audio in product((-1, 0, 1, 2, 3, 7, 8, 0x20000002, 0x02000000), (-1, 0, 7)):
        yield dict(mode=mode, audio=audio)
    for j in range(6):
        yield dict(page=j)
        yield dict(item=j)
    for flag in (0, 1, 0x23, 0x55, 0x7f, 0x99, 0xfe, 0xff):
        yield dict(flags=flag, repeat=True, change=True)


class Configuration(OriginalImage):
    def __init__(self, root):
        super().__init__(root, CONFIG, 19362, 'c77adad50cc6b1831ff7de000cc83f80f8c033a49637a3280aa7780a6e11763d',
                         ASSETS, 0x404062, 1165, 'ab185e980a65a1874eb05df561d71a2cc81e94ea4977fa076c9f5d2178650417')
        assert digest(self.image[DEFAULTS-BASE:DEFAULTS-BASE+578]) == (
            '2cedbb3de92ad520d36636878f14512804b9699f583e21205146a6c41a9c6f64')
        attrs = json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']
        assert {n: attrs[n]['va'] for n in DATA} == DATA
        assert self.image[0x7e940:0x7e94c] == b'ign_win.btz\0'

    def observe(self, code, c, verbose=False):
        e = self.mapped((), None)
        if code is not None:
            assert 0 < len(code) < 0x6000
            e.mem_map(CANDIDATE, 0x6000)
            e.mem_write(CANDIDATE, code)
        e.mem_write(SETTINGS, b'\xad'*1431)
        e.mem_write(0x4be730, words(c.get('mode', 0)))
        e.mem_write(0x4be874, words(c.get('audio', 1)))
        e.mem_write(STACK-0x800, b'\xc3'*0x800)
        e.reg_write(UC_X86_REG_FPCW, 0x37f)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        for i in range(6):
            flags = c.get('flags', 0)
            if 'single' in c:
                flags = (1 << (c['single']%8)) if i == c['single']//8 else 0
                if not c['enabled']:
                    flags ^= 255
            e.mem_write(GUARDS+4*i, words(0xca58b700|flags))
        if 'page' in c:
            e.mem_write(LOCALIZED+100*c['page']+12, words(0))
        if 'item' in c:
            p = read_word(e, LOCALIZED+100*c['item']+60)
            e.mem_write(p+16, words(0xdead0000))
        data = bytearray((i*17+45) & 255 for i in range(1431))
        data[:4] = words(c.get('version', 30))
        data[12:16] = words(c.get('choice', 3))
        data[1415:1419] = words(c.get('players', 2))
        size = c.get('length', -1)
        faults, calls, events = [], [], []

        def callback(uc, addr, length, name):
            sp = uc.reg_read(UC_X86_REG_ESP)
            pc = read_word(uc, sp)
            if addr == DEFAULTS:
                # Run the same real, authenticated default-settings child.
                events.append((name,))
                calls.append(name)
                return
            if addr == CHECK:
                assert read_word(uc, sp+4) == 0x47e940
                result = -1 if size >= 0 else 0
                ev = (name, result)
            elif addr == READ:
                path, dest, n, off = struct.unpack('<4I', uc.mem_read(sp+4, 16))
                assert path == 0x47e940 and off == 0 and n in (4, 1431)
                assert (n == 4 and STACK-128 < dest < STACK) or (n == 1431 and dest == SETTINGS)
                before = bytes(uc.mem_read(dest, n))
                if n == 4:
                    assert before == bytes(4)
                copied = min(n, size)
                if copied:
                    uc.mem_write(dest, bytes(data[:copied]))
                ev = (name, n, copied, digest(before), digest(uc.mem_read(dest, n)))
                result = 0
            else:
                assert addr == PREVIEW
                result = 0x5ac00400
                ev = (name, memory_digest(uc, BASE, self.size))
            events.append(ev)
            calls.append(ev)
            uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
            uc.reg_write(UC_X86_REG_ECX, 0x12347319)
            uc.reg_write(UC_X86_REG_EDX, 0x80432675)
            uc.reg_write(UC_X86_REG_ESP, sp+4)
            uc.reg_write(UC_X86_REG_EIP, pc)

        def access(uc, kind, a, n, value, op):
            if BASE <= a < BASE+self.size:
                if op == 'r':
                    value = int.from_bytes(uc.mem_read(a, n), 'little')
                events.append((op, a, n, value & ((1 << (8*n))-1)))

        def invalid(uc, kind, a, n, value, arg):
            faults.append((kind, a, n))
            return False

        for name, va in CALLS.items():
            e.hook_add(UC_HOOK_CODE, callback, name, begin=va, end=va)
        e.hook_add(UC_HOOK_MEM_READ, access, 'r')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w')
        e.hook_add(UC_HOOK_MEM_INVALID, invalid)
        returns = []
        for repeat in range(1+int(c.get('repeat', False))):
            if repeat:
                e.reg_write(UC_X86_REG_ESP, STACK)
                if c['change']:
                    e.mem_write(0x47dfa8, words(*[0x580001+73*i for i in range(8)]))
            try:
                e.emu_start(CONFIG if code is None else CANDIDATE, STOP, count=75000)
            except UcError:
                if not faults:
                    raise
            if faults:
                break
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            returns.append(e.reg_read(UC_X86_REG_EAX))
            assert returns[-1] == ROOT_PAGE
            if code is None:
                assert read_word(e, 0x4c50f0) == 25
                assert all(read_word(e, 0x4be8c8+100*i) == read_word(e, LOCALIZED+100*i) for i in range(6))
                assert all(read_word(e, GUARDS+i*4) == 0xca58b7ff for i in range(6))
        final = dict(calls=calls, faults=faults, image=memory_digest(e, BASE, self.size),
                     sp=read_word(e, STACK), returns=returns,
                     fp=[e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)])
        if not verbose:
            events = dict(count=len(events), first=events[:3], last=events[-4:],
                          sha256=digest(json.dumps(events, separators=(',', ':')).encode()))
        return dict(final=final, accesses=events)

    def compare(self, bodies):
        results = []
        for c in cases():
            ref = self.observe(None, c)
            assert self.observe(None, c) == ref
            outcomes = {k: self.observe(b, c) for k, b in bodies.items()}
            results.append(row(json.dumps(c, sort_keys=True), ref, outcomes))
        assert len(results) == len({r['case'] for r in results}) == 221
        assert sum(bool(r['original']['final']['faults']) for r in results) == 15
        return results
