"""Replay both readiness barriers with scripted transport results at the cdecl boundary."""
from dataclasses import dataclass
from itertools import product
import struct

from unicorn import (UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE,
                     UC_MEM_READ_PROT, UC_MEM_WRITE_PROT, UC_MEM_WRITE_UNMAPPED,
                     UC_PROT_NONE, UC_PROT_READ, UcError)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS,
                              UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPSW,
                              UC_X86_REG_FPTAG, UC_X86_REG_FP6, UC_X86_REG_FP7)

from memory_digest import memory_digest
from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 OriginalImage, read_word, row, words)

DISPATCHER = 0x4172b0
DISPATCHER_SHA = 'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2'
STATE, COUNT, ACTIVE = 0x552f10, 0x50f7a8, 0x50f878
HOST, TICKS, READY = 0x63a3dc, 0x63a464, 0x63a470
SEND, RECEIVE = 0x45a140, 0x45a1f0
CALLS = {'_Network_Send': SEND, '_Network_Receive': RECEIVE}
MASK = 0xffffffff


@dataclass(frozen=True)
class Barrier:
    name: str
    entry: int
    extent: int
    sha: str
    call: int
    packet: int
    request: int
    reply: int
    threshold: int
    phase: int

    @property
    def data(self):
        return {'_g_networkLocalState': ACTIVE - 0x68, '_g_networkPlayerCount': COUNT,
                '_g_menuCarModelActiveSlots': READY, '_g_menuNetworkReadyRetryTicks': TICKS,
                '_g_menuNetworkHostPeerSlot': HOST, f'_g_menu{self.name}ReadyPacket': self.packet}


LOAD = Barrier('Load', 0x40d3d0, 492, 'f228938d3cf8051ed6a32e0044165a98b29f92ff91ab05214b56ca27fd035916',
               0x417b77, 0x4c1b50, 9, 10, 5, 3)
START = Barrier('Start', 0x40d5c0, 470, 'cf3fca2be20ceb13c6bac5a6e67f846bf79b3a985fb7e32634f80cb565efb259',
                0x417bba, 0x4c2b50, 3, 4, 10, 4)


def cases(b):
    # A receive tuple is (return code, resolved slot, marker). None leaves the
    # marker intact, including across an error followed by another peer's call.
    for mode in (0, 1, 2, 5, -1, 0x80000003):
        yield f'ignore-{mode}', dict(mode=mode)
    for count in (-0x80000000, -1, 0, 1, 2, 5, 8, 23):
        for df in (0, 1):
            yield f'preloaded-{count}-df{df}', dict(count=count, ready=[1] * max(0, count), df=df)
    for n, flag in product((0, 1, 2), (0, 2, -1, 0x10001)):
        flags = [1, 1, 1]
        flags[n] = flag
        yield f'missing-{n}-{flag}', dict(ready=flags)
    drain = dict(active=[1, 0, 2], rx=[(1, 1, b.request), (1, 0, 99), (1, 0, b.request),
                                      (0, 0, 88), (1, 2, b.request), (0xbd7, 2, None)])
    yield 'drain-and-remap', drain
    yield 'duplicate', dict(count=2, active=[1, 1], rx=[(1, 0, b.request), (1, 0, b.request)])
    yield 'stale-after-error', dict(count=2, active=[1, 1],
                                    rx=[(2, 0, b.request), (1, 0, None)])
    yield 'unchecked-negative', dict(count=1, active=[1], rx=[(1, -3, b.request)])
    yield 'unchecked-wrap', dict(count=2, active=[1], rx=[(1, 0x40000001, b.request)])
    yield 'unchecked-fault', dict(count=1, active=[1], rx=[(1, 0x400000, b.request)])
    yield 'grow-on-receive', dict(count=1, active=[1, 1], ready=[0, 1],
                                  rx=[(1, 0, b.request)], after_rx={COUNT: 2})
    yield 'shrink-on-receive', dict(active=[1, 1, 1], ready=[1, 0, 0], after_rx={COUNT: 1})
    yield 'live-active', dict(active=[1, 0, 0], after_rx={ACTIVE + 8: 1})
    yield 'grow-on-send', dict(count=1, ready=[1], after_tx={COUNT: 3, b.packet: 0x76543210})
    yield 'shrink-on-send', dict(ready=[1] * 3, after_tx={COUNT: 1, STATE: 4})
    yield 'count-at-reply', dict(count=0, count_change=(3, 1))
    yield 'count-at-recount', dict(count=0, count_change=(2, 2), ready=[1, 1])
    yield 'count-after-scan', dict(ready=[1, 0, 0], count_change=(6, 1))
    yield 'phase-alias-count', dict(state=COUNT - 8, count=2, ready=[1, 1])
    yield 'phase-alias-slot', dict(state=READY - 8, count=2, ready=[1, 1])

    for ticks, (outcome, reply) in product(
            (-0x80000000, -1, 0, b.threshold - 1, b.threshold, b.threshold + 1, 0x7ffffffe, 0x7fffffff),
            [('ok', (1, 1, b.reply)), ('other-peer', (1, 0, b.reply)),
             ('request', (1, 1, b.request)), ('error', (0xc08, 1, b.reply)),
             ('empty', (0, 1, None)), ('not-one', (2, 1, b.reply))]):
        yield f'client-{ticks}-{outcome}', dict(mode=4, ticks=ticks, rx=[reply])
    client = dict(mode=4, ticks=b.threshold, rx=[(1, 2, b.reply)])
    yield 'host-changed-on-send', dict(client, after_tx={HOST: 2})
    yield 'host-changed-on-receive', dict(client, after_rx={HOST: 2})
    yield 'host-changed-twice', dict(client, after_tx={HOST: 2}, after_rx={HOST: 0})
    yield 'negative-host', dict(mode=4, ticks=b.threshold, host=-1, rx=[(1, -1, b.reply)])
    yield 'alias-retry', dict(client, state=TICKS - 8, after_rx={HOST: 2})
    yield 'short-receive', dict(mode=4, marker=b.reply, rx=[(1, 1, None)])

    # Protected pages and partial commits, including the count-before-clear hazard.
    for name, page, permission in [('mode', STATE, UC_PROT_NONE), ('count', COUNT, UC_PROT_NONE),
                                   ('marker', b.packet, UC_PROT_READ), ('ready', READY, UC_PROT_NONE),
                                   ('phase', STATE, UC_PROT_READ)]:
        yield 'fault-' + name, dict(ready=[1] * 3, protect=(page, permission))
    yield 'fault-credit', dict(drain, protect=(READY, UC_PROT_READ))
    yield 'fault-retry', dict(client, protect=(TICKS, UC_PROT_READ))
    yield 'fault-request', dict(client, protect=(b.packet, UC_PROT_READ))
    yield 'fault-client-phase', dict(client, after_rx={HOST: 2}, protect=(STATE, UC_PROT_READ))
    yield 'fault-send-reload', dict(ready=[1] * 3, protect_after_send=True)
    if b == LOAD:
        for df in (0, 1):
            for prefix in (0, 1, 5, 22):
                yield f'fault-clear-{prefix}-df{df}', dict(count=23, ready=[1] * 23, df=df,
                                                          clear_prefix=prefix)
    for df, pc, rc, depth in product((0, 1), (0, 0x200, 0x300), range(4), (0, 2)):
        yield f'drain-df{df}-pc{pc}-rc{rc}-depth{depth}', dict(
            drain, df=df, cw=0x7f | pc | (rc << 10), depth=depth)


class Oracle(OriginalImage):
    def __init__(self, root, barrier):
        self.barrier = barrier
        b = barrier
        super().__init__(root, b.entry, b.extent, b.sha, DISPATCHER, b.call, 2664, DISPATCHER_SHA)

    def observe(self, code, c):
        b = self.barrier
        state = c.get('state', STATE)
        e = self.mapped((state,), code)
        e.mem_write(STACK + 8, b'\xcd' * 64)
        e.mem_write(READY - 96, b'\x5a' * 192)
        e.mem_write(state, words(c.get('mode', 3), 0x13572468, b.phase - 1))
        e.mem_write(COUNT, words(c.get('count', 3)))
        e.mem_write(ACTIVE, words(*(c.get('active', []) + [0] * 24)[:24]))
        e.mem_write(READY, words(*(c.get('ready', []) + [0] * 23)[:23]))
        e.mem_write(TICKS, words(c.get('ticks', 0)))
        e.mem_write(HOST, words(c.get('host', 1)))
        e.mem_write(LOAD.packet, b'\x4c' * 1024)
        e.mem_write(START.packet, b'\x53' * 1024)
        e.mem_write(b.packet, words(c.get('marker', 0x77777777)))
        df = c.get('df', 0)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202 | (df << 10))
        e.reg_write(UC_X86_REG_FPCW, c.get('cw', 0x37f))
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        fp = [UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG]
        if c.get('depth'):
            e.reg_write(UC_X86_REG_FP7, (0xc000000000000000, 16383))
            e.reg_write(UC_X86_REG_FP6, (0xc000000000000000, 16384))
            e.reg_write(UC_X86_REG_FPTAG, 0x0fff)
            e.reg_write(UC_X86_REG_FPSW, 6 << 11)
            fp.extend([UC_X86_REG_FP7, UC_X86_REG_FP6])
        before = [e.reg_read(reg) for reg in fp]
        trace, faults, sends, receives = [], [], [], []
        count_reads = 0
        clear_stores = None

        def protect(address, permission):
            e.mem_protect(address & ~4095, 4096, permission)
            trace.append(('protect', address & ~4095, permission))

        def data(uc, kind, address, width, value, op):
            nonlocal count_reads, clear_stores
            assert width == 4
            if op == 'read':
                if address == COUNT:
                    count_reads += 1
                    change = c.get('count_change')
                    if change and count_reads == change[0]:
                        uc.mem_write(COUNT, words(change[1]))
                        trace.append(('replace-count', change[1]))
                value = read_word(uc, address)
            trace.append((op, address, width, value & MASK))
            if op == 'write' and 'clear_prefix' in c:
                if address == state + 8:
                    clear_stores = 0
                elif clear_stores is not None:
                    clear_stores += 1

        def callback(uc, address, size, _):
            nonlocal clear_stores
            if clear_stores is not None and clear_stores == c['clear_prefix']:
                protect(READY, UC_PROT_READ)
                clear_stores = None
            if address not in (SEND, RECEIVE):
                return
            sp = uc.reg_read(UC_X86_REG_ESP)
            if address == RECEIVE:
                ret, slot, packet, length, all_players = struct.unpack('<5I', uc.mem_read(sp, 20))
                assert sp + 20 <= min(slot, length) and max(slot, length) <= STACK - 4
                assert abs(slot - length) >= 4 and packet == b.packet and all_players == 0
                assert read_word(uc, length) == 1024
                peer = read_word(uc, slot)
                script = c.get('rx', [])
                status, resolved, marker = script[len(receives)] if len(receives) < len(script) else (0, peer, None)
                receives.append((peer, read_word(uc, packet), status, resolved, marker))
                trace.append(('receive', packet, 1024, all_players, *receives[-1]))
                uc.mem_write(slot, words(resolved))
                uc.mem_write(length, words(0 if marker is None else 4))
                if marker is not None:
                    uc.mem_write(packet, words(marker))
                changes = c.get('after_rx', {}) if len(receives) == 1 else {}
            else:
                ret, peer, packet, length = struct.unpack('<4I', uc.mem_read(sp, 16))
                assert packet == b.packet and length == 4
                sends.append((peer, read_word(uc, packet)))
                status = 0xbe0 if len(sends) % 2 else 1
                trace.append(('send', packet, length, *sends[-1], status))
                changes = c.get('after_tx', {}) if len(sends) == 1 else {}
                if c.get('protect_after_send'):
                    protect(COUNT, UC_PROT_NONE)
            for cell, value in changes.items():
                uc.mem_write(cell, words(value))
                trace.append(('callback-write', cell, value))
            uc.reg_write(UC_X86_REG_EAX, status)
            uc.reg_write(UC_X86_REG_ECX, 0xccaa55cc)
            uc.reg_write(UC_X86_REG_EDX, 0x552211dd)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, ret)

        def invalid(uc, kind, address, width, value, _):
            faults.append((kind, address, width))
            return False

        if 'protect' in c:
            protect(*c['protect'])
        e.hook_add(UC_HOOK_MEM_READ, data, 'read', BASE, BASE + self.size - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, data, 'write', BASE, BASE + self.size - 1)
        e.hook_add(UC_HOOK_MEM_INVALID, invalid)
        e.hook_add(UC_HOOK_CODE, callback)
        try:
            e.emu_start(b.entry if code is None else CANDIDATE, STOP, count=100000)
        except UcError:
            if not faults:
                raise
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert e.mem_read(STACK, 72) == words(STOP, state) + b'\xcd' * 64
            assert e.reg_read(UC_X86_REG_EFLAGS) & 0x400 == df << 10
            assert [e.reg_read(reg) for reg in fp] == before
        return dict(accesses=trace, final=dict(
            memory=memory_digest(e, BASE, self.size), faults=faults, sends=sends, receives=receives,
            mode=read_word(e, state), phase=read_word(e, state + 8), ticks=read_word(e, TICKS),
            marker=read_word(e, b.packet), flags=list(struct.unpack('<23I', e.mem_read(READY, 92))),
            fp=before if not faults else None, df=df if not faults else None))

    def compare(self, bodies):
        results = []
        for name, case in cases(self.barrier):
            original = self.observe(None, case)
            assert original == self.observe(None, case), name
            check_original(self.barrier, name, case, original)
            variants = {k: self.observe(body, case) for k, body in bodies.items()}
            results.append(row(name, original, variants))
        assert sum(not r['comparisons']['negative']['final_equal'] for r in results) > 0
        return results


def check_original(b, name, case, outcome):
    """Independent checks on protocol milestones and the original's first faults."""
    final, trace = outcome['final'], outcome['accesses']
    if name.startswith('fault-') or name == 'unchecked-fault':
        (kind, address, size), = final['faults']
        assert size == 4
        if name == 'unchecked-fault':
            assert (kind, address) == (UC_MEM_WRITE_UNMAPPED, READY + 0x1000000)
        elif name.startswith('fault-clear-'):
            step = -4 if case['df'] else 4
            assert (kind, address) == (UC_MEM_WRITE_PROT, READY + step * case['clear_prefix'])
            assert final['phase'] == 3
        else:
            expected = {
                'fault-mode': STATE, 'fault-count': COUNT, 'fault-marker': b.packet,
                'fault-ready': READY, 'fault-phase': STATE + 8, 'fault-credit': READY + 4,
                'fault-retry': TICKS, 'fault-request': b.packet, 'fault-client-phase': STATE + 8,
                'fault-send-reload': COUNT
            }[name]
            read = name in ('fault-mode', 'fault-count', 'fault-ready', 'fault-send-reload')
            assert (kind, address) == (UC_MEM_READ_PROT if read else UC_MEM_WRITE_PROT, expected), name
        if name == 'fault-count':
            assert final['marker'] == 0x77777777
        return
    assert not final['faults'], name
    assert trace[0][:3] == ('read', case.get('state', STATE), 4)
    if name.startswith('ignore-'):
        assert len(trace) == 1
    if name.startswith('preloaded-'):
        count = case['count']
        assert [item[1] for item in trace[:3]] == [STATE, COUNT, b.packet]
        assert final['sends'] == [(i, b.reply) for i in range(count)]
        assert final['phase'] == (b.phase if count >= 0 else b.phase - 1)
        assert final['marker'] == (b.reply if count >= 0 else 0)
        if count >= 0:
            at = trace.index(('write', b.packet, 4, b.reply))
            assert trace[at-1][1] == COUNT
            assert sum(item[:2] == ('read', COUNT) for item in trace[:at]) == (
                (count + 3 if count else 2) + int(b == START))
            at = trace.index(('write', STATE + 8, 4, b.phase))
            tail = [('read', COUNT, 4, count)] if b == LOAD else []
            if b == LOAD:
                step = -4 if case['df'] else 4
                tail.extend(('write', READY + step * i, 4, 0) for i in range(count))
            assert trace[at + 1:] == tail
    if name.startswith('missing-'):
        assert not final['sends'] and final['phase'] == b.phase - 1
    if name.startswith('drain-'):
        assert [event[:2] for event in final['receives']] == [(0, 0)] * 4 + [(2, 88), (2, 0)]
        assert final['sends'] == [(i, b.reply) for i in range(3)]
        assert final['phase'] == b.phase
    if name.startswith('client-'):
        sent = case['ticks'] in (b.threshold, b.threshold + 1, 0x7ffffffe)
        assert final['ticks'] == (0 if sent else (case['ticks'] + 1) & MASK)
        assert final['sends'] == ([(1, b.request)] if sent else [])
        assert len(final['receives']) == 1
        assert final['phase'] == (b.phase if name.endswith('-ok') else b.phase - 1)
    if name == 'count-at-reply':
        assert final['sends'] == ([(0, b.reply)] if b == START else [])
    if name == 'unchecked-negative':
        assert final['ticks'] == 1
    if name == 'unchecked-wrap':
        assert final['flags'][:2] == [0, 1]
    if name.startswith('host-changed'):
        assert final['phase'] == (b.phase - 1 if name.endswith('twice') else b.phase)
