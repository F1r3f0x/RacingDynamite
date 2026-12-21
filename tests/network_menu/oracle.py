"""Differential x86 execution for polling, lobby and transition packets."""
from itertools import product
import struct

from unicorn import (UcError, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE,
                     UC_HOOK_MEM_INVALID, UC_PROT_NONE, UC_PROT_READ)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EFLAGS,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 OriginalImage, digest, read_word, words)
from memory_digest import memory_digest

MASK = 0xffffffff
POLL, SYNC, LOBBY = 0x459e80, 0x40d200, 0x40cec0
SEND, RECEIVE, FILTER, FORMAT = 0x45a140, 0x45a1f0, 0x40e690, 0x4695c0
STATE, SETTINGS, BUFFER, LOBBY_BUFFER = 0x4be710, 0x4bf580, 0x4c0b50, 0x4bfb50
PLAYERS, SLOT, TICKS, CAR = 0x63a3d8, 0x63a3dc, 0x63a458, 0x63a45c
SESSION, COUNT, IDS, LIMIT, LOCAL = 0x4bab04, 0x50f7a8, 0x50f7b0, 0x50f80c, 0x50f810
FLAGS, ENUM_IDS, ENUM_FLAGS, ENUM_DATA, DATA, ENUM_N = 0x50f878, 0x50f8d8, 0x50f988, 0x50f9f0, 0x5102f0, 0x510bec
OBJECT, TABLE, ENUM, CAPS, DETAILS = 0x710000, 0x710100, 0x710500, 0x710510, 0x710520
CALLS = {'_Network_Send': SEND, '_Network_Receive': RECEIVE, '_Network_PollPlayers': POLL,
         '_Menu_FilterCarIndex': FILTER, '_sprintf': FORMAT}
DATA_ADDR = {
    '_g_networkPlayerCount': COUNT, '_g_networkPlayerIds': IDS, '_g_networkPlayerLimitReached': LIMIT,
    '_g_networkLocalState': LOCAL, '_g_networkSession': SESSION, '_g_networkEnumPlayerIds': ENUM_IDS,
    '_g_networkEnumActive': ENUM_FLAGS, '_g_networkEnumRecords': ENUM_DATA,
    '_g_networkPlayerRecords': DATA, '_g_networkEnumCount': ENUM_N,
    '_Network_EnumPlayersCallback@20': 0x45acd0, '_g_menuNetworkSessionPlayerCount': PLAYERS,
    '_g_menuNetworkHostPeerSlot': SLOT, '_g_menuNetworkLobbyTickCounter': TICKS,
    '_g_menuSelectedCarPreviewIndex': CAR, '_g_menuNetworkPacketBuffer': BUFFER,
    '_g_menuLobbyPacket': LOBBY_BUFFER, '_g_logStringFormat': 0x4920e8,
}
SYNC_SHA = '85f0af1eb82c6adb20c268e8ed373805b1edfb95162cec38f66ac98a1a041e9c'
SPECS = {
    SYNC: (456, SYNC_SHA, 0x402c00, 0x403148, 3307,
           'c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e'),
    LOBBY: (818, 'dc2c023d0a683be952ddc9b553e7ff053b9bcd1e901d630993651051466fbcc3',
            0x409fb0, 0x40b595, 6127,
            '0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f'),
    POLL: (683, '41dc7e505c7a1adc773efad319a2511b94c6ee4fc09f3919e93e42c9f3e3da68',
           SYNC, 0x40d284, 456, SYNC_SHA),
}


def poll_cases():
    for count, ids in product((0, 1, 3, 22, 23), ([], [101], [102, 201, 101], [204, 204])):
        yield dict(count=count, ids=ids)
    for failure in ('enum', 'caps', 'player0', 'player1', 'player2'):
        for seed in (3, 229):
            yield dict(failure=failure, seed=seed)
    for mode in ('skip', 'prune', 'duplicate', 'change-session', 'shrink', 'grow',
                 'negative-enum', 'append23', 'full', 'flags-clear', 'nonone'):
        yield dict(mode=mode)
    for fault in ('null', 'caps', 'details', 'clear', 'publish', 'copy',
                  'prune', 'enum-flags', 'id-clear', 'players'):
        yield dict(fault=fault)


def menu_cases(entry):
    for mode in (-1, 0, 1, 2, 5, 0x80000003):
        yield dict(mode=mode)
    for count, seed, mode in product((-1, 0, 1, 3, 8, 23), (1, 206), (3, 4)):
        yield dict(mode=mode, count=count, seed=seed)
    for mode, effect in product((3, 4), ('grow', 'shrink', 'send-fail', 'mode-switch',
                                        'receive-shrink', 'poll-fail', 'selection', 'no-write')):
        yield dict(mode=mode, effect=effect)
    for mode, fault in product((3, 4), ('state', 'packet', 'count', 'settings')):
        yield dict(mode=mode, fault=fault)
    if entry == SYNC:
        for players, selection in product((-1, 0, 1, 3, 8), (0, 1, 2, 7)):
            yield dict(mode=4, players=players, selection=selection)
        for marker, ret in product((0, 1, 6, 7, 8, 9), (-1, 0, 1, 2)):
            yield dict(mode=4, marker=marker, ret=ret)
        for effect in ('live-filter', 'live-packet', 'live-count', 'edge', 'alias'):
            yield dict(mode=4, effect=effect)
    else:
        for mode, tick, count in product((3, 4), (-1, 0, 4, 5, 6, 0x7fffffff), (0, 2, 5)):
            yield dict(mode=mode, tick=tick, count=count)
        for mode, marker, ret, slot in product((3, 4), (0, 1, 6, 7), (0, 1, 2), (-1, 0, 2)):
            yield dict(mode=mode, marker=marker, ret=ret, slot=slot)
        for mode, effect in product((3, 4), ('tick-reset', 'all-active', 'all-inactive',
                                             'exact-ready', 'edge', 'name14', 'name15')):
            yield dict(mode=mode, effect=effect)


class Oracle(OriginalImage):
    def __init__(self, root, entry):
        super().__init__(root, entry, *SPECS[entry])
        self.entry = entry
        assert digest(self.image[FILTER-BASE:FILTER-BASE+27]) == (
            'bc19ba605213a23de3a83c16b2a87055b0b1a00698903f67b3994e8de82b2e99')
        assert self.image[0x920e8:0x920eb] == b'%s\0'
        if entry != POLL:
            assert self.image[self.call-10-BASE:self.call-BASE] == (
                b'\x68' + words(SETTINGS) + b'\x68' + words(STATE))

    def cases(self):
        return poll_cases() if self.entry == POLL else menu_cases(self.entry)

    def setup(self, code, args, seed):
        e = self.mapped(args, code)
        e.mem_write(STACK-0x800, bytes((i * 13 + seed) & 255 for i in range(0x800)))
        e.mem_write(0x50f000, bytes([seed]) * 0x2000)
        e.reg_write(UC_X86_REG_FPCW, 0x27f if seed & 1 else 0xb7f)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        return e

    def execute(self, e, code, args, trace, hook, ranges):
        faults = []
        def access(uc, kind, a, size, value, op):
            if any(lo <= a < hi for lo, hi in ranges):
                if op == 'r':
                    value = int.from_bytes(uc.mem_read(a, size), 'little')
                trace.append((op, a, size, value & ((1 << (size * 8)) - 1)))

        def fault(uc, kind, a, size, value, data):
            faults.append((kind, a, size))
            return False

        e.hook_add(UC_HOOK_MEM_READ, access, 'r')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w')
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        e.hook_add(UC_HOOK_CODE, hook)
        try:
            e.emu_start(self.entry if code is None else CANDIDATE, STOP, count=100000)
        except UcError:
            if not faults:
                raise
        final = dict(faults=faults, memory=memory_digest(e, BASE, self.size),
                     arguments=bytes(e.mem_read(STACK, 4 + len(args) * 4)).hex())
        # Sent bytes remain a final externally visible output even when
        # the originating stack buffer disappears on function return.
        final['outbound'] = [(event[1], event[3], event[4]) for event in trace if event[0] == 'send']
        if not faults:
            assert e.reg_read(UC_X86_REG_ESP) == STACK + 4 and e.reg_read(UC_X86_REG_EIP) == STOP
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            final['fp'] = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
            if self.entry in (POLL, LOBBY):
                final['eax'] = e.reg_read(UC_X86_REG_EAX)
        return dict(final=final, accesses=trace)

    def observe(self, code, c):
        if self.entry == POLL:
            return self.poll(code, c)
        return self.menu(code, c)

    def poll(self, code, c):
        seed, mode = c.get('seed', 73), c.get('mode')
        e = self.setup(code, (), seed)
        trace = []
        error, fault = c.get('failure'), c.get('fault')
        e.mem_map(OBJECT, 4096)
        e.mem_write(OBJECT, words(TABLE, TABLE))
        e.mem_write(TABLE + 48, words(ENUM))
        e.mem_write(TABLE + 56, words(CAPS))
        e.mem_write(TABLE + 76, words(DETAILS))
        e.mem_write(SESSION, words(0 if fault == 'null' else OBJECT))
        count = {'append23': 22, 'full': 23}.get(mode, c.get('count', 3))
        e.mem_write(COUNT, words(count))
        e.mem_write(IDS, words(*range(101, 124)))
        e.mem_write(FLAGS, words(*([1, 2, 0] * 8)))
        ids = c.get('ids', [101, 102, 201])
        if mode == 'prune':
            ids = []
        if mode == 'duplicate':
            ids = [201, 201]
        if mode == 'append23':
            ids = [201, 202]
        if mode == 'full':
            ids = list(range(101, 124))
        if fault == 'caps':
            e.mem_write(TABLE + 56, words(0))
        if fault == 'details':
            e.mem_write(TABLE + 76, words(0))
        pending = False
        trap = {'clear': ENUM_IDS + 88, 'id-clear': ENUM_FLAGS + 88, 'enum-flags': ENUM_N,
                'prune': LOCAL+96}.get(fault)
        def prevent(uc, kind, address, size, value, data):
            nonlocal pending
            if address == trap:
                pending = True
        if trap:
            e.hook_add(UC_HOOK_MEM_WRITE, prevent)
        details = 0
        def hook(uc, addr, size, data):
            nonlocal details, pending
            if pending:
                pending = False
                uc.mem_protect(0x50f000, 4096, UC_PROT_READ)
            if addr not in (ENUM, CAPS, DETAILS):
                return
            n = {ENUM: 5, CAPS: 3, DETAILS: 4}[addr]
            sp = uc.reg_read(UC_X86_REG_ESP)
            pc, *args = struct.unpack('<' + 'I' * (1 + n), uc.mem_read(sp, 4 * (1 + n)))
            assert args[0] in (OBJECT, OBJECT + 4)
            if addr == ENUM:
                assert (args[1], args[2], args[4]) == (0, 0x45acd0, 16)
                assert STACK - 256 <= args[3] < STACK
                trace.append(('enum', args[0], args[1], args[2], args[4],
                              bytes(uc.mem_read(args[3], 4)).hex()))
                for i, who in enumerate(ids):
                    uc.mem_write(ENUM_IDS + 4*i, words(who))
                    flag = 0 if mode == 'skip' else 2 if mode == 'nonone' else 1
                    uc.mem_write(ENUM_FLAGS + 4*i, words(flag))
                    uc.mem_write(ENUM_DATA + 100*i, f'name-{i}\0'.encode())
                uc.mem_write(ENUM_N, words(-1 if mode == 'negative-enum' else len(ids)))
                if mode == 'change-session':
                    uc.mem_write(SESSION, words(OBJECT + 4))
                failed = error == 'enum'
            else:
                caps = args[-2]
                assert bytes(uc.mem_read(caps, 40)) == words(40) + bytes(36)
                assert args[-1] == 0
                trace.append(('caps' if addr == CAPS else 'player', *args[:-2], args[-1]))
                what = 'caps' if addr == CAPS else 'player' + str(details)
                failed = error == what
                k = details + (7 if addr == CAPS else 20)
                uc.mem_write(caps, words(40, 0 if mode == 'flags-clear' else (k & 1)*2,
                                         11*k, 12*k, 13*k, 14*k, 15*k, 16*k, 17*k, 18*k))
                if addr == CAPS:
                    if fault in ('publish', 'copy', 'prune', 'players'):
                        if fault == 'copy':
                            uc.mem_protect(0x510000, 4096, UC_PROT_READ)
                        elif fault == 'publish':
                            uc.mem_protect(0x50f000, 4096, UC_PROT_READ)
                        elif fault == 'prune':
                            uc.mem_write(ENUM_N, words(0))
                        else:
                            uc.mem_protect(0x510000, 4096, UC_PROT_NONE)
                else:
                    details += 1
                    if details == 1 and mode in ('shrink', 'grow'):
                        uc.mem_write(COUNT, words(1 if mode == 'shrink' else count + 2))
            finish(uc, pc, sp + 4*(1 + n), 0x80004005 if failed else 0)
        return self.execute(e, code, (), trace, hook,
                            [(0x50f000, 0x511000), (SESSION, SESSION+4), (OBJECT, TABLE+128)])

    def menu(self, code, c):
        mode, seed, count = c['mode'], c.get('seed', 87), c.get('count', 3)
        effect, fault = c.get('effect'), c.get('fault')
        lobby = self.entry == LOBBY
        packet = LOBBY_BUFFER if lobby else BUFFER
        settings = packet - 0x6c if effect == 'alias' else SETTINGS
        args = (STATE, settings)
        e = self.setup(code, args, seed)
        e.mem_write(STATE, words(mode, 0, 9, 2 if effect == 'exact-ready' else 7))
        e.mem_write(settings, bytes([seed]) * 0x597)
        e.mem_write(settings + 0x153, words(3))
        for i in range(8):
            name = f'Car-{i}'.encode()
            if not i and effect in ('name14', 'name15'):
                name = b'X' * int(effect[-2:])
            e.mem_write(settings+0x6c+15*i, name+b'\0')
        e.mem_write(packet, bytes([seed]) * 1024)
        e.mem_write(COUNT, words(count))
        flags = [1, 0, 1, 2] * 6
        if effect in ('all-active', 'all-inactive'):
            flags = [int(effect == 'all-active')] * 24
        e.mem_write(FLAGS, words(*flags))
        e.mem_write(PLAYERS, words(8, c.get('slot', -1 if lobby else 1)))
        e.mem_write(TICKS, words(c.get('tick', 5), c.get('selection', 1)))
        if fault == 'state':
            e.mem_protect(STATE & ~4095, 4096, UC_PROT_NONE)
        elif fault == 'count':
            e.mem_protect(COUNT & ~4095, 4096, UC_PROT_NONE)
        elif fault == 'settings':
            args = (STATE, 0)
            e.mem_write(STACK + 8, words(0))
        elif fault == 'packet':
            e.mem_protect(packet & ~4095, 4096, UC_PROT_NONE)
        trace = []
        sends = receives = maps = 0
        def hook(uc, address, size, data):
            nonlocal sends, receives, maps
            if address not in (POLL, RECEIVE, SEND, FORMAT, FILTER):
                return
            sp = uc.reg_read(UC_X86_REG_ESP)
            pc, a, b, d, f = struct.unpack('<5I', uc.mem_read(sp, 20))
            if address == FILTER:
                trace.append(('map', a))
                maps += 1
                if effect == 'live-filter':
                    uc.mem_write(CAR, words(maps % 3))
                return  # execute the actual selection mapper
            if address == POLL:
                trace.append(('poll',))
                if effect == 'tick-reset':
                    uc.mem_write(TICKS, words(3))
                result = 3000 if effect == 'poll-fail' else 1
            elif address == RECEIVE:
                assert b == packet and read_word(uc, d) == 1024
                receives += 1
                marker = c.get('marker', (7 if mode == 3 else 1) if lobby else 6)
                result = c.get('ret', 1)
                # Receive-all does not look at the incoming slot. Record its
                # seeded bytes too, before the stub replaces the output.
                trace.append(('receive', read_word(uc, a), b, read_word(uc, d), f, result))
                if effect != 'no-write':
                    payload = bytearray(244)
                    struct.pack_into('<7I', payload, 0, marker, 3, 4, 5, 6,
                                     c.get('players', 3) & MASK, 11)
                    for i in range(24):
                        struct.pack_into('<I', payload, 28+4*i, 0x80000001+i)
                    for i in range(8):
                        name = f'wire-{i}'.encode()
                        payload[124+i*15:124+i*15+len(name)] = name
                    if lobby:
                        payload[12:19] = b'Remote\0'
                    uc.mem_write(a, words(1 if effect != 'edge' else 6))
                    uc.mem_write(d, words(244))
                    uc.mem_write(packet, bytes(payload))
                if effect == 'receive-shrink':
                    uc.mem_write(COUNT, words(1))
                if effect == 'mode-switch':
                    uc.mem_write(STATE, words(4))
            elif address == SEND:
                assert d in (4, 8, 27, 244)
                result = 3011 if effect == 'send-fail' else 1
                trace.append(('send', a, b if b == packet else 'local', d,
                              bytes(uc.mem_read(b, d)).hex(), result))
                sends += 1
                if sends == 1 and effect in ('grow', 'shrink'):
                    uc.mem_write(COUNT, words(5 if effect == 'grow' else 1))
                if effect == 'selection':
                    uc.mem_write(CAR, words(2))
            else:
                assert b == DATA_ADDR['_g_logStringFormat']
                raw = bytes(uc.mem_read(d, 256)).split(b'\0', 1)[0]
                assert len(raw) < 256
                trace.append(('format', a if a < STACK-2048 else 'local', b, d, raw.hex()))
                uc.mem_write(a, raw+b'\0')
                if effect == 'live-packet':
                    uc.mem_write(packet, words(8))
                if effect == 'live-count':
                    uc.mem_write(PLAYERS, words(1))
                result = len(raw)
            finish(uc, pc, sp+4, result)

        return self.execute(e, code, args, trace, hook,
                            [(0x4be000, 0x4c2000), (0x50f000, 0x511000), (0x63a000, 0x63b000)])


def finish(e, pc, sp, value):
    e.reg_write(UC_X86_REG_EAX, value & MASK)
    e.reg_write(UC_X86_REG_ECX, 0xcafebabe)
    e.reg_write(UC_X86_REG_EDX, 0xfe123456)
    e.reg_write(UC_X86_REG_ESP, sp)
    e.reg_write(UC_X86_REG_EIP, pc)
