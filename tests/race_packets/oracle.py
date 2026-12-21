"""Observe complete packet producers/consumers against the Windows original."""
from itertools import product
from pathlib import Path
import json
import struct

from unicorn import (UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE,
                     UC_HOOK_MEM_INVALID, UC_PROT_NONE, UC_PROT_READ, UcError)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EFLAGS,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from memory_digest import memory_digest
from table_init.contract import (BASE, STACK, STOP, CANDIDATE, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)

TX, RX, DISPATCH = 0x40e0a0, 0x40d7a0, 0x4172b0
CALLER_HASH = 'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2'
SPECS = {
    TX: (1514, '16d6eacf1909dd10d6fea5be7240064495dd8b9bd6deb6eca9cc3426f7b91c27',
         DISPATCH, 0x41758f, 2664, CALLER_HASH),
    RX: (2289, '416d74ea3334bac47d077fbad7deea3feafdaeff939de04d2b0fa9a0f1d5fd83',
         DISPATCH, 0x4175b7, 2664, CALLER_HASH)
}
SEND, RECEIVE, FILTER = 0x45a140, 0x45a1f0, 0x40e690
COUNT, LOCAL, ACTIVE = 0x50f7a8, 0x50f810, 0x50f878
STATE, EVENT, QUIT = 0x552f10, 0x54f97c, 0x54f9a8
OUTPUT, INPUT, LIVE = 0x63a310, 0x4c3b50, 0x63a460
PLAYERS, HOST, SELECT = 0x63a3d8, 0x63a3dc, 0x63a45c
RACERS, CAMERAS, OTHER, SIZE = 0x700000, 0x730000, 0x738000, 0x39000
STRIDE, VIEW = 0x484c, 0x1d0
COMMON = {
    '_g_networkPlayerCount': COUNT, '_g_networkLocalState': LOCAL,
    '_g_menuNetworkSessionPlayerCount': PLAYERS, '_g_menuNetworkHostPeerSlot': HOST,
    '_g_gameNetworkEventCode': EVENT, '_g_gameQuittingPlayerIndex': QUIT,
}
DATA = {
    TX: dict(COMMON, _g_menuOutgoingRacePacket=OUTPUT, _g_menuSelectedCarPreviewIndex=SELECT),
    RX: dict(COMMON, _g_menuIncomingRaceBuffer=INPUT, _g_menuIncomingRacePacket=LIVE)
}
CALLS = {
    TX: {'_Network_Send': SEND, '_Menu_FilterCarIndex': FILTER},
    RX: {'_Network_Receive': RECEIVE, '_Menu_FilterCarIndex': FILTER}
}


def cases(entry):
    for mode, count in product((-1, 0, 1, 2, 5, 0x80000003), (-1, 0, 3)):
        yield dict(mode=mode, racers=count)
    for mode, count, racers, seed in product((3, 4), (-1, 0, 1, 3, 8, 23),
                                              (-1, 0, 1, 3, 8), (9, 167)):
        yield dict(mode=mode, count=count, racers=racers, seed=seed)
    for mode, option in product((3, 4), ('all-zero', 'nonone', 'failure', 'grow', 'shrink',
                                         'live-players', 'swap-host', 'change-index',
                                         'alias-racer', 'alias-camera', 'alias-packet')):
        yield dict(mode=mode, option=option)
    for mode, fault in product((3, 4), ('mode', 'count', 'active', 'racer', 'camera',
                                        'packet', 'command', 'event', 'players')):
        yield dict(mode=mode, fault=fault)
    if entry == TX:
        for mode, event, selection in product((3, 4), (0, 1, -1, 0x10000, 0x80008001), (-1, 0, 1, 3)):
            yield dict(mode=mode, event=event, selection=selection)
        for mode, option in product((3, 4), ('toggle-event', 'live-event-player', 'replace', 'short')):
            yield dict(mode=mode, option=option)
    else:
        for mode, index, selection in product((3, 4), (0, 1, 2, 3, 0xffff, 0x8000), (-1, 0, 1, 2)):
            yield dict(mode=mode, index=index, selection=selection)
        for mode, event, command in product((3, 4), (0, 1, 0x7fff, 0x8000, 0xffff),
                                             (0, 1, 0x7fff, 0x8000, 0xffff)):
            yield dict(mode=mode, event=event, command=command)
        for mode, before, flag in product((3, 4), (-128, -1, 0, 1, 127, 255), (0, 1, 127, 128, 255)):
            yield dict(mode=mode, before=before, flag=flag)
        for mode, option in product((3, 4), ('redirect', 'sequence', 'late-remap', 'wrong-peer',
                                             'invalid', 'short', 'stale', 'host-change', 'no-write')):
            yield dict(mode=mode, option=option)
        for high, low in ((0, 0), (0x80000000, 0), (0x7ff01234, 0xdeadbeef), (0xfff00000, 0)):
            yield dict(mode=3, high=high, low=low)


def message(c, order):
    payload = bytearray((c.get('seed', 37) + i*7 + order*29) & 255 for i in range(198))
    option = c.get('option')
    marker = 6 if option == 'invalid' or option == 'sequence' and order == 0 else 5
    index = c.get('index', 2 if option != 'sequence' else order)
    struct.pack_into('<IHHHH', payload, 0, marker, index, c.get('command', 0xfffe),
                     c.get('event', 0x8000) & 0xffff, 0xffff if order == 1 else 0)
    payload[192:198] = bytes([0x80, c.get('flag', 255), 127, 0xfe, 1, 0xf0])
    return bytes(payload)


class Review(OriginalImage):
    def __init__(self, root, entry):
        super().__init__(root, entry, *SPECS[entry])
        self.entry = entry
        assert digest(self.image[FILTER-BASE:FILTER-BASE+27]) == (
            'bc19ba605213a23de3a83c16b2a87055b0b1a00698903f67b3994e8de82b2e99')
        call = self.call-BASE
        assert self.image[call-5:call] == b'\x68' + words(STATE)
        assert self.image[call+5:call+8] == (b'\x83\xc4\x0c' if entry == TX else b'\x83\xc4\x14')

    def observe(self, code, c):
        tx = self.entry == TX
        mode, seed = c['mode'], c.get('seed', 37)
        option, fault = c.get('option'), c.get('fault')
        count, racers = c.get('count', 3), c.get('racers', 3)
        r = RACERS
        camera = CAMERAS
        if option == 'alias-racer':
            camera = RACERS
        elif option == 'alias-camera':
            camera = RACERS + STRIDE - 8
        elif option == 'alias-packet':
            camera = OUTPUT-40 if tx else INPUT-40
        if fault == 'racer':
            r = 0
        if fault == 'camera':
            camera = 0
        args = [STATE, r, camera]
        if not tx:
            args += [c.get('low', 0x89abcdef), c.get('high', 0x3fa1fedc)]
        e = self.mapped(args, code)
        e.mem_map(RACERS, SIZE)
        e.mem_write(RACERS, bytes((seed+i*23) & 255 for i in range(256)) * (SIZE//256))
        e.mem_write(STACK-0x800, bytes([seed]) * 0x800)
        e.mem_write(STATE, words(mode, 0xdeadbeef, 4))
        e.mem_write(COUNT, words(count))
        flags = [1, 0, 2, 0] * 6
        if option == 'all-zero':
            flags = [0] * 24
        if option == 'nonone':
            flags = [2, 0xffffffff, 256] * 8
        e.mem_write(ACTIVE, words(*flags))
        e.mem_write(PLAYERS, words(racers, 1))
        e.mem_write(SELECT, words(c.get('selection', 1), OTHER))
        e.mem_write(EVENT, words(c.get('event', -7)))
        e.mem_write(QUIT, words(1))
        e.mem_write(INPUT, bytes([seed]) * 1024)
        e.mem_write(OUTPUT, bytes([seed ^ 255]) * 198)
        e.mem_write(OTHER, message(c, 5))
        for i in range(8):
            e.mem_write(RACERS + STRIDE*i + 0x53c, words(c.get('before', 0)))
            e.mem_write(RACERS + STRIDE*i + 0x550, words(9))
            e.mem_write(RACERS + STRIDE*i + 0x4844, words(0xffff8001+i, 0))
        e.reg_write(UC_X86_REG_FPCW, 0x27f if seed & 1 else 0x37f)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        trace, faults, outgoing = [], [], []
        receives = {}
        maps = 0
        if fault:
            address = dict(mode=STATE, count=COUNT, active=ACTIVE, packet=OUTPUT if tx else INPUT,
                           command=RACERS+STRIDE*2+0x4844, event=EVENT, players=PLAYERS).get(fault)
            if address:
                e.mem_protect(address & ~4095, 4096, UC_PROT_NONE)
        pending = None
        redirects = 0

        def access(uc, kind, addr, size, value, op):
            nonlocal pending
            if not (BASE <= addr < BASE + self.size or RACERS <= addr < RACERS + SIZE):
                return
            if op == 'r':
                value = int.from_bytes(uc.mem_read(addr, size), 'little')
            trace.append((op, addr, size, value & ((1 << (8*size))-1)))
            if not tx and option == 'redirect' and addr == LIVE and op == 'r':
                pending = OTHER if redirects % 2 == 0 else INPUT

        def hook(uc, addr, n, data):
            nonlocal maps, redirects, pending
            if pending is not None:
                uc.mem_write(LIVE, words(pending))
                trace.append(('redirect', pending))
                redirects += 1
                pending = None
            if addr not in (FILTER, SEND, RECEIVE):
                return
            sp = uc.reg_read(UC_X86_REG_ESP)
            pc, a, b, d, f = struct.unpack('<5I', uc.mem_read(sp, 20))
            if addr == FILTER:
                maps += 1
                trace.append(('map', a))
                if option in ('change-index', 'late-remap'):
                    uc.mem_write(SELECT, words((maps+1) % 3))
                return
            if addr == SEND:
                assert tx and b == OUTPUT and d == 198
                payload = bytes(uc.mem_read(b, d)).hex()
                trace.append(('send', a, b, d, payload))
                outgoing.append((a, payload))
                result = 3011 if option == 'failure' else 1
                if option == 'toggle-event':
                    uc.mem_write(EVENT, words(0 if len(outgoing) % 2 else 0x1234))
                if option == 'live-event-player':
                    uc.mem_write(QUIT, words(len(outgoing)))
                if option == 'replace':
                    uc.mem_write(OUTPUT, bytes([0xaa])*198)
                if option == 'short':
                    uc.mem_write(PLAYERS, words(-1))
            else:
                assert not tx and b == INPUT and read_word(uc, d) == 1024 and f == 0
                slot = read_word(uc, a)
                ordinal = receives.get(slot, 0)
                receives[slot] = ordinal+1
                available = 0 if option == 'failure' else 3 if option in ('sequence', 'stale') else 1
                result = int(ordinal < available)
                returned = (slot + 1) & 0xffffffff if option == 'wrong-peer' else slot
                payload = message(c, ordinal)
                if option == 'short':
                    payload = payload[:8]
                if option == 'no-write' or option == 'stale' and ordinal:
                    payload = b''
                trace.append(('receive', slot, b, read_word(uc, d), f, result, returned,
                              payload.hex() if result else ''))
                if result:
                    uc.mem_write(a, words(returned))
                    uc.mem_write(d, words(len(payload)))
                    if payload:
                        uc.mem_write(b, payload)
                    if option == 'host-change':
                        uc.mem_write(HOST, words(2))
            if option == 'grow':
                uc.mem_write(COUNT, words(5))
            if option == 'shrink':
                uc.mem_write(COUNT, words(1))
            if option == 'swap-host':
                uc.mem_write(HOST, words(0))
            if option == 'live-players':
                uc.mem_write(PLAYERS, words(1))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x13572468)
            uc.reg_write(UC_X86_REG_EDX, 0xcafebabe)
            uc.reg_write(UC_X86_REG_ESP, sp+4)
            uc.reg_write(UC_X86_REG_EIP, pc)

        def invalid(uc, kind, address, width, value, data):
            faults.append((kind, address, width))
            return False

        e.hook_add(UC_HOOK_MEM_READ, access, 'r')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w')
        e.hook_add(UC_HOOK_CODE, hook)
        e.hook_add(UC_HOOK_MEM_INVALID, invalid)
        try:
            e.emu_start(self.entry if code is None else CANDIDATE, STOP, count=200000)
        except UcError:
            if not faults:
                raise
        final = dict(faults=faults, memory=memory_digest(e, BASE, self.size),
                     arrays=memory_digest(e, RACERS, SIZE), outbound=outgoing,
                     stack=bytes(e.mem_read(STACK, 4+4*len(args))).hex())
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            final['fp'] = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
        return dict(final=final, accesses=trace)

    def compare(self, bodies):
        results = []
        for case in cases(self.entry):
            observed = self.observe(None, case)
            assert observed == self.observe(None, case)
            outputs = {name: self.observe(code, case) for name, code in bodies.items()}
            results.append(row(json.dumps(case, sort_keys=True), observed, outputs))
        assert len(results) == len({r['case'] for r in results})
        assert len(results) == (226 if self.entry == TX else 358)
        assert sum(bool(r['original']['final']['faults']) for r in results) == 16
        return results
