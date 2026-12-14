"""Track interleaved shared stores, allocation and controller selection."""
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_ESP

from table_init.contract import BASE, CANDIDATE, OriginalImage, digest, execute, read_word, row, words

RESET, CALLOC, FATAL = 0x41fe60, 0x45afb0, 0x446560
MODE, SAVED, COUNT, TRACK = 0x527f6c, 0x6393a0, 0x6192f0, 0x552fc4
POSITIONS, PLAYER, DEVICES, TABLE = 0x563d00, 0x552ffc, 0x4ba9f0, 0x700000
RECORDS, POOL, BYTES, POSITION = 0x563d7c, 0x55307c, 0x494980, 0x54f9d0


class Reset(OriginalImage):
    def __init__(self, root):
        super().__init__(root, RESET, 556, '1c1a75ab9973675ad85deb102ead2ca893f2b605c13db0eea11acc31b1687afe',
                         0x418c40, 0x418c92, 386, '62bda8d486aa464ff4e2fe36eaf1f21036acfe9c9fd3298d56d5aea6ed7e9320')
        self.targets = dict(_Mem_Calloc=CALLOC, _Mem_FatalOutOfMemory=FATAL)
        self.bindings = dict(
            _g_variable553280=0x553280, _g_variable553070=0x553070, _g_PlayerCarChoice=0x5530a8,
            _g_raceTrialLimitFlag563C60=0x563c60, _g_RaceTimer=0x54f980,
            _g_resetShake527F40=0x527f40, _g_CurrentTrackIndex=TRACK,
            _g_raceOrderingElapsedTime5285D8=0x5285d8, _g_resetTrack619310=0x619310,
            _g_resetBeep563C38=0x563c38, _g_resetWord5285D0=0x5285d0,
            _g_resetWords54F948=0x54f948, _g_subTickAccumulator54F9A0=0x54f9a0,
            _g_resetWord5DB03C=0x5db03c, _g_leaderVehicle4949A4=0x4949a4,
            _g_raceOrderingResetState5530E0=0x5530e0, _g_racePaused=0x494990,
            _g_pauseMenuSelection=0x563c04, _g_SplitScreenMode=0x552f58,
            _g_resetHudPhase552F68=0x552f68, _g_gameNetworkEventCode=0x54f97c,
            _g_resetWord563CE0=0x563ce0, _g_resetWord5531B8=0x5531b8, _g_resetWord54F988=0x54f988,
            _g_TimeTrialActive=0x563da0, _g_IsAttractDemoMode=0x5daff0,
            _g_resetWord525E2C=0x525e2c, _g_ConfirmationPromptType=0x601674,
            _g_resetFinish5531C0=0x5531c0, _g_cameraTickAccumulator563BD0=0x563bd0,
            _g_cameraTickTimeElapsed563D48=0x563d48, _g_variable5532C8=0x5532c8,
            _g_resetWord563C64=0x563c64, _g_resetMusicVolume552F4C=0x552f4c,
            _g_resetWord54F978=0x54f978, _g_gameMode527F6C=MODE, _g_gameSavedSettings=SAVED,
            _g_NumRacers=COUNT, _g_resetSavedPositions563D00=POSITIONS,
            _g_gamePlayerQuitFlags=0x6036f0, _g_resetPlayerWords553010=0x553010,
            _g_resetWord563D44=0x563d44, _g_resetEliminationCount527F24=0x527f24,
            _g_variable55307C=POOL, _g_variable5530B8=0x5530b8,
            _g_raceOrderingTrackIndex552F54=0x552f54, _g_pRaceOrderingTrackRecords563D7C=RECORDS,
            _g_variable494980=BYTES, _g_resetRacePosition54F9D0=POSITION,
            _g_resetTurbo5DB038=0x5db038, _g_resetHudTimers6192A0=0x6192a0,
            _g_pGamePlayers=PLAYER, _g_joystickDevices=DEVICES)

    def observe(self, code, mode, count, saved, first, second, change):
        e = self.mapped((), code)
        e.mem_map(TABLE, 4096)
        e.mem_write(0x490000, b'\x77'*0x1b0000)
        e.mem_write(SAVED+0xf3, words(saved))
        e.mem_write(TABLE+8, words(first))
        e.mem_write(TABLE+84, words(second))
        e.mem_write(TABLE+256+84, words(3))
        for address, value in ((MODE, mode), (COUNT, count), (TRACK, 6), (POOL, 9), (BYTES, -600),
                               (PLAYER, 0 if change == 'null' else TABLE)):
            e.mem_write(address, words(value))
        calls, events = [], []
        reads = 0

        def external(uc, pc, size, data):
            result = 0xc1234567
            args = ()
            if pc == CALLOC:
                sp = uc.reg_read(UC_X86_REG_ESP)
                args = (read_word(uc, sp+4), read_word(uc, sp+8))
                result = 0 if change == 'fail' else 0x734500
                if change == 'mode':
                    uc.mem_write(MODE, words(3))
                    uc.mem_write(COUNT, words(9))
                    uc.mem_write(BYTES, words(0x7fffffff))
            elif pc == FATAL:
                uc.mem_write(MODE, words(3))
            calls.append((pc, args, result))
            events.append(('call', pc, args, result))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0xaaaaaaaa)
            uc.reg_write(UC_X86_REG_EDX, 0xbbbbbbbb)

        def access(uc, kind, address, size, value, op):
            nonlocal reads
            if op == 'r':
                if address == PLAYER:
                    reads += 1
                    if reads == 2 and change in ('redirect', 'missing'):
                        uc.mem_write(PLAYER, words(TABLE+256 if change == 'redirect' else 0))
                if address == RECORDS and change == 'clear':
                    uc.mem_write(RECORDS, words(0))
                value = int.from_bytes(uc.mem_read(address, size), 'little')
            events.append((op, address, size, value & 0xffffffff))

        for pc in self.targets.values():
            e.mem_write(pc, b'\xc3')
            e.hook_add(UC_HOOK_CODE, external, begin=pc, end=pc)
        for hook, op in ((UC_HOOK_MEM_READ, 'r'), (UC_HOOK_MEM_WRITE, 'w')):
            e.hook_add(hook, access, op, begin=BASE, end=TABLE+4095)
        faults = execute(e, RESET if code is None else CANDIDATE)
        if code is None:
            assert bool(faults) == (change in ('null', 'missing'))
            assert read_word(e, 0x54f984) == 0xbff00000
            length = count if mode == saved == 0 and count > 0 else 0
            assert bytes(e.mem_read(POSITIONS, 36)) == bytes(length*4) + b'\x77'*(36-length*4)
            if mode == 2:
                assert calls[0][:2] == (CALLOC, (9, 0x49d40))
                assert len(calls) == (2 if change in ('fail', 'clear') else 1)
            else:
                assert not calls
            if not faults:
                enabled = first in (1, 3) and (second in (1, 3) or change == 'redirect')
                assert reads == 1 + (first in (1, 3))
                assert read_word(e, DEVICES+4) == 1 and read_word(e, DEVICES+72) == enabled
                if read_word(e, MODE) == 3:
                    assert read_word(e, POSITION) == (read_word(e, COUNT)-1) & 0xffffffff
        return dict(final=dict(calls=calls, faults=faults, players=digest(e.mem_read(TABLE, 4096)),
                               world=digest(e.mem_read(0x490000, 0x1b0000))), accesses=events)

    def compare(self, variants):
        cases = [(m, n, s, 1, 3, 'usual') for m in (0, 2, 3) for n in (-1, 0, 1, 6, 8, 9) for s in (0, 1)]
        cases.extend((1, 2, 0, a, b, 'devices') for a in (-1, 0, 1, 2, 3) for b in (-1, 0, 1, 2, 3))
        cases.extend((2, 4, 0, 3, 0, c) for c in ('null', 'missing', 'redirect', 'fail', 'clear', 'mode'))
        cases.append((3, -2147483648, 1, 0, 0, 'wrap'))
        return [row('-'.join(map(str, args)), self.observe(None, *args),
                    {k: self.observe(body, *args) for k, body in variants.items()}) for args in cases]
