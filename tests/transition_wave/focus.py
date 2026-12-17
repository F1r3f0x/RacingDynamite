"""Leaderboard selection, viewport fallback and the independent intro camera."""
from itertools import product
import json
import math
import re
import struct

import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UcError
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EFLAGS,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from table_init.contract import (BASE, STACK, CANDIDATE, STOP, PRESERVED, VALUES, OriginalImage,
                                 digest, words, read_word, row)
from windows_tracking import load_target
from memory_digest import memory_digest

LEADER, INTRO = 0x438050, 0x43d410
VIEW, EDGE, ALTERNATE, FALLTHROUGH = 0x436990, 0x4372e8, 0x43731c, 0x437463
COUNT, MODE, RACERS, LEAD, WAIT = 0x6192f0, 0x527f6c, 0x5daffc, 0x4949a4, 0x4949a8
CLOCK, ACTIVE, CONFIG, PARAM = 0x54f980, 0x5285c0, 0x5daff4, 0x47a7b0
RESULT, TRACK, CAMERA = 0x601664, 0x552fc4, 0x563d20
HEAP, CARS, END = 0x800000, 0x840000, 0x850000
STRIDE = 0x484c
COEFF = struct.pack('<4d', 30., 120., -.5, -1./30)
NAMES = {LEADER: '_Race_UpdateLeader', INTRO: '_Race_UpdateIntroCamera'}
DATA = {
    LEADER: {'_g_NumRacers': COUNT, '_g_gameMode527F6C': MODE,
             '_g_pGameRacerStates': RACERS, '_g_leaderVehicle4949A4': LEAD,
             '_g_leaderDebounceTimer4949A8': WAIT},
    INTRO: {'_g_RaceTimer': CLOCK, '_g_ActiveVehicleIndex': ACTIVE,
            '_g_pGameRacerStates': RACERS, '_g_pVehicleConfigs': CONFIG,
            '_g_raceIntroCameraCoefficients': PARAM},
}
VIEW_DATA = {'_g_CurrentTrackIndex': TRACK, '_g_CinematicCameraAngleState': CAMERA,
             '_g_resultsState601664': RESULT}


def real(x):
    return struct.pack('<d', float(x))


class Focus(OriginalImage):
    def __init__(self, root, entry):
        super().__init__(root, LEADER, 303, '9483d73816a31e8146f245c5b8de22cb8110ce989d88c0e6bea405bbbbb9ca28',
                         VIEW, EDGE, 5784, '0d38d70605aef2b37d3ba6193ad2b757f68cf56027a13d4fbca01519de91496f')
        assert entry in NAMES
        self.entry = entry
        image = self.image
        assert digest(image[INTRO-BASE:INTRO-BASE+297]) == '751164d076edba5bb7fef32c33684c295e404be11293954b2f447a7d8df99a00'
        assert image[PARAM-BASE:PARAM-BASE+32] == COEFF
        # Distinguish a real caller from a fixture-only call. There is no
        # observed direct edge or absolute relocated pointer to the latter.
        sites = {LEADER: [], INTRO: []}
        for m in re.finditer(b'[\xe8\xe9]', image[:-4]):
            off = m.start()
            dest = BASE+off+5+struct.unpack_from('<i', image, off+1)[0]
            if dest in sites:
                sites[dest].append(BASE+off)
        assert sites == {LEADER: [EDGE], INTRO: []}
        pe = pefile.PE(data=load_target(root)[1])
        assert not any(struct.unpack_from('<I', image, item.rva)[0] in sites
                       for block in pe.DIRECTORY_ENTRY_BASERELOC for item in block.entries if item.type == 3)
        declared = json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']
        expected = {**DATA[INTRO], **DATA[LEADER], **VIEW_DATA}
        assert {n: declared[n]['va'] for n in expected} == expected


    def observe(self, code, profile):
        leader = self.entry == LEADER
        view = profile.get('viewport', False)
        effect = profile.get('effect')
        e = self.mapped((), code, caller=view)
        e.mem_map(HEAP, END-HEAP)
        e.mem_write(STACK-0x700, b'\xa5'*0x700)
        e.reg_write(UC_X86_REG_FPCW, profile.get('cw', 0x37f))
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        players = HEAP+1 if effect == 'unaligned' else HEAP
        cars = CARS+1 if effect == 'unaligned' else CARS
        e.mem_write(RACERS, words(players))
        if leader:
            mode, ranks, skips = map(profile.get, ('mode', 'ranks', 'skips'))
            e.mem_write(MODE, words(mode))
            e.mem_write(COUNT, words(profile.get('count', len(ranks))))
            e.mem_write(LEAD, words(profile['leader'], profile['timer']))
            e.mem_write(RESULT, words(0x76543210))
            e.mem_write(CAMERA, words(0x13572468))
            e.mem_write(TRACK, words(2))
            for i, rank in enumerate(ranks):
                e.mem_write(players+STRIDE*i+0x39c, words(rank))
                e.mem_write(players+STRIDE*i+0x528, words(skips[i]))
            if effect == 'alias':
                e.mem_write(RACERS, words(LEAD-0x39c))
                e.mem_write(LEAD+0x18c, words(0))
            if effect == 'last-fault':
                e.mem_write(RACERS, words(END-STRIDE-0x528))
        else:
            e.mem_write(CLOCK, real(profile['clock']))
            e.mem_write(ACTIVE, words(profile['id']))
            e.mem_write(CONFIG, words(cars))
            for i in range(9):
                r, c = players+STRIDE*i, cars+200*i
                e.mem_write(r, real(profile.get('x', 109.375+7*i)))
                e.mem_write(r+16, real(profile.get('z', -45.75+i)))
                e.mem_write(r+0xf8, words(0x80000000+i, 0x7ff80000+i))
                e.mem_write(c+8, real(profile.get('angle', .625+i)))
                e.mem_write(c+0x54, words(profile.get('distance', 287+i)))
                e.mem_write(c+0x78, real(profile.get('last', 120.875-i)))
                e.mem_write(c+0x88, real(-29.125+i))
                e.mem_write(c+0xa8, words(0xabc1, 0xabc2))
            if effect == 'alias':
                e.mem_write(CONFIG, words(players+0x54))
                e.mem_write(players+0x54+8, real(1.125))
                e.mem_write(players+0x54+0x54, words(111))
            if effect == 'config-null':
                e.mem_write(CONFIG, words(0))
            if effect == 'last-fault':
                e.mem_write(CONFIG, words(END-0xac))
            if effect == 'angle-fault':
                e.mem_write(CONFIG, words(HEAP-0x20))
            if effect == 'heading-fault':
                e.mem_write(RACERS, words(END-0xfc))
        if effect == 'racers-null':
            e.mem_write(RACERS, words(0))

        events, faults, states = [], [], []
        indices = 0

        def observe(uc, kind, address, size, value, op):
            nonlocal indices
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            events.append((op, address, size, value & ((1 << (8*size))-1)))
            if effect == 'shrink' and address == players+0x39c:
                uc.mem_write(COUNT, words(1))
            if effect == 'grow' and address == players+0x528:
                uc.mem_write(COUNT, words(4))
            if effect == 'rotate-racers' and address == players+0x528:
                uc.mem_write(RACERS, words(players+STRIDE))
            if address == PARAM and effect == 'retime':
                uc.mem_write(CLOCK, real(profile['second']))
            if effect == 'redirect' and address in (cars+0x54, players+16, cars+0x88) and op == 'r':
                uc.mem_write(ACTIVE, words({cars+0x54: 1, players+16: 2, cars+0x88: 3}[address]))
            if effect == 'interleave' and address == ACTIVE:
                indices += 1
                if indices == 4:
                    uc.mem_write(ACTIVE, words(5))
            if effect == 'move-pool' and address == cars+0x78 and op == 'w':
                uc.mem_write(CONFIG, words(cars+200))
                uc.mem_write(RACERS, words(players+STRIDE))

        def fail(uc, kind, address, size, value, unused):
            faults.append((kind, address, size))
            return False

        def stop(uc, ip, size, unused):
            uc.emu_stop()

        for first, last in ((BASE, BASE+self.size), (HEAP, END)):
            e.hook_add(UC_HOOK_MEM_READ, observe, 'r', begin=first, end=last-1)
            e.hook_add(UC_HOOK_MEM_WRITE, observe, 'w', begin=first, end=last-1)
        e.hook_add(UC_HOOK_MEM_INVALID, fail)
        if view:
            for ip in (ALTERNATE, FALLTHROUGH):
                e.hook_add(UC_HOOK_CODE, stop, begin=ip, end=ip)
        start = EDGE if view else self.entry if code is None else CANDIDATE
        for step in range(profile.get('countdown', 1)):
            e.mem_write(STACK-4, words(profile.get('prior', -1)))
            e.mem_write(STACK, words(STOP))
            e.reg_write(UC_X86_REG_ESP, STACK+4 if view else STACK)
            try:
                e.emu_start(start, STOP, count=15000)
            except UcError:
                if not faults:
                    raise
                break
            ip = e.reg_read(UC_X86_REG_EIP)
            assert ip in ((ALTERNATE, FALLTHROUGH) if view else (STOP,))
            assert e.reg_read(UC_X86_REG_ESP) == STACK+4 and read_word(e, STACK) == (EDGE+5 if view else STOP)
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            fp = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
            state = dict(end=ip, fp=fp)
            if leader:
                state.update(rank=read_word(e, RESULT) if view else e.reg_read(UC_X86_REG_EAX),
                             leader=read_word(e, LEAD), timer=read_word(e, WAIT), camera=read_word(e, CAMERA))
            else:
                state.update(cameras=digest(e.mem_read(cars, 9*200)))
            states.append(state)
        if view and code is not None:
            assert e.mem_read(EDGE+1, 4) == words(CANDIDATE-EDGE-5)
            e.mem_write(EDGE+1, words(LEADER-EDGE-5))
        final = dict(faults=faults, image=memory_digest(e, BASE, self.size),
                     memory=memory_digest(e, HEAP, END-HEAP), states=states)
        return dict(final=final, accesses=events)


    def compare(self, variants):
        assert set(variants) == {'candidate', 'negative'}
        leader = self.entry == LEADER
        results = []
        for profile in leaders() if leader else cameras():
            reference = self.observe(None, profile)
            assert reference == self.observe(None, profile)
            actual = {n: self.observe(v, profile) for n, v in variants.items()}
            states = reference['final']['states']
            if leader and profile.get('countdown') == 23 and not any(profile['skips']):
                chosen = 0 if profile['mode'] == 3 else 3
                assert [s['leader'] for s in states] == [1]*20+[chosen]*3
                assert [s['timer'] for s in states] == list(range(1, 22))+[0, 0]
                assert actual['negative']['final']['states'][19]['leader'] == chosen
            if leader and profile.get('countdown') == 23 and all(profile['skips']):
                assert all(s['end'] == ALTERNATE and not s['leader'] and not s['camera'] for s in states)
                assert [s['timer'] for s in states] == list(range(1, 24))
            if not leader and profile.get('effect') == 'retime' and profile['second'] == 'nan':
                assert any(op == 'w' and addr == CARS+0xac for op, addr, _, _ in reference['accesses'])
            label = json.dumps(profile, allow_nan=False, sort_keys=True, separators=(',', ':'))
            results.append(row(label, reference, actual))
        assert len(results) == (210 if leader else 163)
        assert sum(bool(x['original']['final']['faults']) for x in results) == (6 if leader else 9)
        return results



def leaders():
    def case(mode, ranks=(4, 2, 3, 1), skips=(0, 0, 0, 0), timer=20, leader=0, **extra):
        return dict(mode=mode, ranks=ranks, skips=skips, timer=timer, leader=leader, **extra)

    for mode, timer, leader in product((-1, 0, 1, 2, 3, 4), (-2147483648, -1, 0, 19, 20, 21, 2147483647), (0, 3)):
        yield case(mode, timer=timer, leader=leader)
    for mode in (0, 3):
        for ranks in ((0, -1, -2, -1), (4, 3, 3, 4), (1, 2, 2, 1), (1, 1, 1, 1),
                      (2147483647, 0, -2147483648, -1), (99, 9, 8, 7)):
            for skips in ((0, 0, 0, 0), (1, 0, -1, 0), (0, 4, -2147483648, 1)):
                yield case(mode, ranks, skips)
        for prior, viewport, count in product((0, 1, -1, 0x12345678), (False, True), (-2, 0, 1, 4)):
            yield case(mode, skips=(1, -1, 1, 2), prior=prior, viewport=viewport, count=count)
        for effect in ('unaligned', 'racers-null', 'alias', 'last-fault', 'shrink', 'grow', 'rotate-racers'):
            yield case(mode, count=1 if effect in ('grow', 'alias') else 4, effect=effect)
        yield case(mode, count=2147483647, effect='last-fault')
        yield case(mode, count=0, effect='racers-null')
        yield case(mode, ranks=(4, 2, 7, 1, 6, 5, 2, 3), skips=(0,)*8, viewport=True)
        yield case(mode, timer=0, leader=1, viewport=True, countdown=23)
        yield case(mode, timer=0, skips=(1,)*4, prior=2, viewport=True, countdown=23)
        yield case(mode, timer=20, ranks=(5, 1, 0, -1), skips=(0, 1, 1, 1), viewport=True)


def cameras():
    def case(clock=51.125, i=0, **extra):
        return dict(clock=clock, id=i, **extra)

    for value in ('-inf', '-0', 0, math.nextafter(30., 0.), 30., math.nextafter(30., 120.), 51.,
                  math.nextafter(120., 0.), 120., math.nextafter(120., 130.), 'inf', 'nan'):
        yield case(value)
        yield case(value, effect='config-null')
        yield case(effect='retime', second=value)
    for distance, angle in product((-2147483648, -899, 0, 3, 2147483647),
                                   ('-0', 0., 1e-318, -.25, 1.125, math.pi/2, math.pi, 117845.75,
                                    2**63, 'inf', '-inf', 'nan')):
        yield case(distance=distance, angle=angle)
    for precision, rounding, i in product((0x7f, 0x27f, 0x37f), range(0, 0x1000, 0x400), (0, 1, 7)):
        yield case(i=i, cw=precision | rounding)
    for effect in ('config-null', 'racers-null', 'angle-fault', 'last-fault', 'heading-fault',
                   'alias', 'unaligned', 'redirect', 'interleave', 'move-pool'):
        yield case(effect=effect)
    for i in (-1, 1, 7, 8, 0x40000000):
        yield case(i=i)
    for unusual in ('inf', '-inf', 'nan', 1e-318, 1.7e308):
        yield case(last=unusual)
        yield case(x=unusual)
        yield case(z=unusual)
    yield case(countdown=8, i=4)
