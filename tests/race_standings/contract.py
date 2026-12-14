"""Progress keys, time ties and late overrides in the results ordering."""
import struct

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_FPCW, UC_X86_REG_FPTAG, UC_X86_REG_FPSW

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

ENTRY, HOTKEYS = 0x440c90, 0x420eb0
ENTRY_SHA = 'b5ff7325c5ca1f8e3b40cd94ef48b1cf770633c14d15d75616900e2508f6ef22'
HOTKEYS_SHA = 'ac1ffd9a0ffb98fcfd32bfb52c9e80b6b15376e1088d76a6865f0f1e012ebeb2'
COUNT, RACERS, NODES, MODE, TIME = 0x6192f0, 0x5daffc, 0x5287f8, 0x527f6c, 0x5285d8
LIMIT, FALLBACK, FLAG, INDEX, TABLE, RESULT, RESET = 0x47a9b8, 0x4972b0, 0x553068, 0x552f54, 0x563d7c, 0x6035e0, 0x5530e0
ARENA, TRACK, END, STRIDE = 0x710000, 0x736000, 0x737000, 0x484c


class StandingOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 1066, ENTRY_SHA, HOTKEYS, 0x4214a3, 3342, HOTKEYS_SHA)
        assert self.image[LIMIT - BASE:LIMIT - BASE + 8] == struct.pack('<d', 250)
        assert self.image[FALLBACK - BASE:FALLBACK - BASE + 32] == words(*range(8))
        self.bindings = dict(_g_NumRacers=COUNT, _g_pGameRacerStates=RACERS, _g_TrackSplineCount=NODES,
                             _g_gameMode527F6C=MODE, _g_raceOrderingElapsedTime5285D8=TIME,
                             _g_raceStandingsThreshold=LIMIT, _g_raceFallbackOrder=FALLBACK,
                             _g_raceOrderingModeFlag553068=FLAG, _g_raceOrderingTrackIndex552F54=INDEX,
                             _g_pRaceOrderingTrackRecords563D7C=TABLE, _g_raceOrderingResult6035E0=RESULT,
                             _g_raceOrderingResetState5530E0=RESET)

    def observe(self, code, mode, count=4, clock=250.0, game=0, nodes=400):
        e = self.mapped((), code)
        e.reg_write(UC_X86_REG_FPCW, 0x37f)
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.mem_map(ARENA, END - ARENA)
        special = mode in ('above', 'equal', 'below', 'bad-track', 'signed')
        for address, value in ((RESET, 7), (COUNT, count), (RACERS, END if mode == 'bad-racer' else ARENA),
                               (NODES, nodes), (MODE, game), (FLAG, special), (INDEX, 1),
                               (TABLE, END if mode == 'bad-track' else TRACK), (RESULT, 88)):
            e.mem_write(address, words(value))
        e.mem_write(TIME, struct.pack('<d', clock))
        e.mem_write(FALLBACK, words(3, 0, 2, 1, 7, 5, 4, 6))
        threshold = dict(above=2731, equal=2730, below=2729, signed=-1).get(mode, 0)
        e.mem_write(TRACK + 26, struct.pack('<h', threshold))
        for i in range(count):
            racer = ARENA + i * STRIDE
            flag, group, lap, gate, adjust = 0, 0, 0, 0, 0
            node = [100, -91, 91, 0, 3, -1, 12, 25][i]
            seconds = [90, 30, 20, 30, 25, 17, 19, 41][i]
            if mode in ('tied', 'unordered', 'other-flag'):
                flag = (2 if mode == 'other-flag' else 1) if i in (0, 2) else 0
                group = 7 if flag else 0
                if mode == 'unordered' and i == 1:
                    seconds = float('nan')
            if mode == 'mixed':
                flag, group, lap, gate, adjust = i % 3, i % 2, i % 4, i % 2, 17 - i * 11
            if mode == 'extreme':
                node, lap, gate, adjust = -2**31 + i, 2**31 - i, 1, 2**31 - 1 + i
            if mode == 'penalty':
                flag, group, node, adjust = int(i == 0), count, 0, 5 - 5 * i
            if mode == 'live-nodes':
                node = 50 if not i else 23
            if mode == 'recheck':
                adjust = -3000 if not i else 0
            e.mem_write(racer + 0x364, words(node))
            e.mem_write(racer + 0x374, words(lap, gate))
            e.mem_write(racer + 0x39c, words(22, group) + struct.pack('<d', seconds))
            e.mem_write(racer + 0x528, words(flag))
            e.mem_write(racer + 0x608, words(adjust))
        trace = []

        def access(uc, kind, address, size, value, op):
            if op == 'r':
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            trace.append((op, address, size, value))
            if mode == 'recheck' and address == ARENA + 0x378:
                uc.mem_write(ARENA + 0x608, words(3000))
            if mode == 'live-nodes' and address == ARENA + 0x364:
                uc.mem_write(NODES, words(200))
            if mode == 'reset-count' and address == RESET:
                uc.mem_write(COUNT, words(0))
            if mode == 'live-fallback' and address == ARENA + 0x39c and op == 'w':
                uc.mem_write(FALLBACK + 4, words(0x7fffffff))

        for start in (*self.bindings.values(), ARENA):
            end = {FALLBACK: FALLBACK + 31, TIME: TIME + 7, LIMIT: LIMIT + 7, ARENA: END - 1}.get(start, start + 3)
            e.hook_add(UC_HOOK_MEM_READ, access, 'r', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'w', begin=start, end=end)
        faults = execute(e, ENTRY if code is None else CANDIDATE)
        ranks = [read_word(e, ARENA + i * STRIDE + 0x39c) for i in range(count)]
        groups = [read_word(e, ARENA + i * STRIDE + 0x3a0) for i in range(count)]
        result = read_word(e, RESULT)
        fp = (e.reg_read(UC_X86_REG_FPCW), e.reg_read(UC_X86_REG_FPTAG), e.reg_read(UC_X86_REG_FPSW) >> 11 & 7)
        if code is None:
            assert read_word(e, RESET) == 0
            assert bool(faults) == mode.startswith('bad-')
            if mode == 'active' and count == 4:
                assert ranks == ([3, 1, 2, 4] if clock >= 250 else [4, 1, 3, 2])
            if mode == 'tied' and count == 4:
                assert groups == [4, 2, 1, 3]
            if mode == 'penalty' and count == 2 and game == 0:
                assert ranks == ([1, 2] if clock >= 250 else [2, 1])
            if mode == 'live-nodes':
                assert ranks == [2, 1]
            if mode == 'recheck':
                assert ranks[0] == 1
            if mode == 'live-fallback':
                assert ranks[1] == 0x80000000
            if mode == 'reset-count':
                assert ranks == [22] and ('r', ARENA + 0x528, 4, 0) in trace
            if special and not faults:
                assert (ranks[0], result) == ((2, 1) if threshold > 2730 else (1, 2))
        return dict(final=dict(memory=digest(e.mem_read(ARENA, END - ARENA)), faults=faults,
                               reset=read_word(e, RESET), result=result, ranks=ranks, groups=groups, fp=fp),
                    accesses=trace)

    def compare(self, variants):
        cases = [(mode,) for mode in ('active', 'tied', 'unordered', 'other-flag', 'above', 'signed', 'bad-track',
                                       'equal', 'below', 'bad-racer')]
        cases += [(mode, count, clock, game) for count in (1, 2, 4, 6, 8)
                  for game in (0, 3) for clock in (249.99, 250, 251, float('nan'))
                  for mode in ('mixed', 'active', 'tied', 'penalty')]
        cases += [('active', 0), ('active', -1), ('active', 0, 0), ('recheck', 4), ('reset-count', 1),
                  ('live-nodes', 2), ('live-fallback', 3, 99), ('equal', 4, 0), ('above', 4, 0)]
        cases += [('extreme', 6, 300, 0, nodes) for nodes in (-2**31, -7, 0, 25, 2**31 - 1)]
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
