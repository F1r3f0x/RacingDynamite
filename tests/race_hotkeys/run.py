"""Run Windows dispatcher calls with real held-key, random scaling and truncation code."""
from pathlib import Path
import struct
import sys

import pefile
from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from port_leaf_contract import check_linked_call
from font_scan.contract import locked_conversion
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, run_contract_v2
from table_init.contract import (BASE, CANDIDATE, STACK, PRESERVED, VALUES, OriginalImage,
                                 digest, read_word, row, words)

SITES = (0x417832, 0x4179e7)
RACERS = 0x700000
CALLS = dict(_Input_ReadHeldNative=0x456070, _Audio_SilenceOutputThunk=0x457910,
             _Timer_GetDeltaTime=0x420c00, _Screenshot_SaveTGA=0x446040,
             _Race_ConfigureScreenResolution=0x43dea0, _Race_SelectHudLayout=0x41f3a0,
             _Race_RebuildHudAssets=0x41f410, _Race_InitGraphicsScene=0x43e2a0,
             _Race_RecalculateStandings=0x440c90, _Audio_CheckCDMediaPresent=0x457b50,
             _Audio_InitCDTracks=0x457da0, _Audio_PlayCDTrack=0x457ed0,
             _Random_GetUnitFloat=0x446180, __ftol=0x46950c)
DATA = {
    '_g_ChampionshipCredits': 0x552f28,
    '_g_CinematicCameraAngleState': 0x563d20,
    '_g_ConfirmationPromptType': 0x601674,
    '_g_CurrentCdTrackNumber': 0x552e54,
    '_g_CurrentTrackIndex': 0x552fc4,
    '_g_IsAttractDemoMode': 0x5daff0,
    '_g_IsSplitScreen': 0x55306c,
    '_g_NumRacers': 0x6192f0,
    '_g_PlayerCarChoice': 0x5530a8,
    '_g_RaceTimer': 0x54f980,
    '_g_ScreenSizeSetting': 0x527f28,
    '_g_TimeTrialActive': 0x563da0,
    '_g_cdAudioMediaPresent': 0x50ef4c,
    '_g_cdTrackCount': 0x50f070,
    '_g_gameHeight563C10': 0x563c10,
    '_g_gameHostQuitFlag': 0x5532ac,
    '_g_gameHostRestartFlag': 0x563ce4,
    '_g_gameMode527F6C': 0x527f6c,
    '_g_gameNetworkEventCode': 0x54f97c,
    '_g_gameQuittingPlayerIndex': 0x54f9a8,
    '_g_gameResolutionMode': 0x552fc0,
    '_g_gameSavedSettings': 0x6393a0,
    '_g_gameSurfaceBuffer563DB0': 0x563db0,
    '_g_gameWidth553000': 0x553000,
    '_g_inputHotkeyOne': 0x479a28,
    '_g_inputHotkeyTimer': 0x479a20,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pauseMenuSelection': 0x563c04,
    '_g_raceCdTrackTable497EB8': 0x497eb8,
    '_g_raceExitFlag563D88': 0x563d88,
    '_g_raceNetworkState': 0x552f10,
    '_g_racePaused': 0x494990,
    '_g_raceResultsSelection563D68': 0x563d68,
    '_g_raceScreenSizeShadow563C6C': 0x563c6c,
    '_g_raceTrialLimitFlag563C60': 0x563c60,
    '_g_resetRacePosition54F9D0': 0x54f9d0,
    '_g_resetTurbo5DB038': 0x5db038,
    '_g_resetWord54F978': 0x54f978,
    '_g_resetWord54F988': 0x54f988,
    '_g_variable527F70': 0x527f70,
    '_g_variable5285C8': 0x5285c8,
    '_g_variable553070': 0x553070,
    '_g_variable553280': 0x553280,
    '_g_variable563C18': 0x563c18,
    '_g_variable5DAFF8': 0x5daff8,
}

FIELDS = dict(last=0x563c18, paused=0x494990, sound=0x5daff8, network=0x552f10,
              selection=0x563c04, prompt=0x601674, screen=0x527f28, width=0x553000,
              height=0x563c10, resolution=0x552fc0, pending=0x5285c8, limit=0x563c60,
              mode=0x527f6c, credits=0x552f28, trial=0x563da0, demo=0x5daff0,
              choice=0x5530a8, result=0x563d68, reset=0x54f988, split=0x55306c,
              count=0x6192f0, camera=0x563d20, music=0x639497, tracks=0x50f070,
              language=0x639933, phase=0x552f18, track=0x552fc4)
SCANS = (25, 88, 78, 74, 13, 12, 1, 28, 156, 15, 41, 200, 208, 203, 205,
         21, 36, 31, 24, 49)


class Hotkeys(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, 0x420eb0, 3342,
                         'ac1ffd9a0ffb98fcfd32bfb52c9e80b6b15376e1088d76a6865f0f1e012ebeb2',
                         0x4172b0, SITES[0], 2664,
                         'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2')
        site = SITES[1]
        assert self.image[site-BASE:site-BASE+5] == b'\xe8' + words(0x420eb0-site-5)

    def linked(self, image, *args):
        result = check_linked_call(image, *args)
        assert len(result['call_rvas']) == 2
        pe = pefile.PE(str(image), fast_load=True)
        for name in ('_g_inputHotkeyTimer', '_g_inputHotkeyOne'):
            offset = DATA[name] - BASE
            assert pe.get_data(result['data_targets'][name], 8) == self.image[offset:offset+8]
        return result

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(RACERS, bytes(0xe000), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
            for site in SITES:
                vm.uc.mem_write(site+1, words(CANDIDATE-site-5))
        # Model the discarded double return with FLDZ, RET.
        vm.uc.mem_write(0x420c00, b'\xd9\xee\xc3')
        add_scoped_code_hooks(vm.uc, {pc: self.service for pc in (*CALLS.values(), 0x4694e0)})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm

    def store(self, uc, kind, address, size, value, data):
        if not STACK-512 <= address < STACK:
            self.trace.append(('write', address, size, value & ((1 << (8*size))-1)))

    def service(self, uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        arg = read_word(uc, sp+4) if pc in (0x456070, 0x457ed0) else None
        self.trace.append(('call', pc, arg))
        if pc in (0x456070, 0x446180, 0x46950c, 0x420c00):
            return
        if pc == 0x457b50:
            self.vm.write(0x50ef4c, words(self.media))
        if pc == 0x440c90:
            for i in range(3):
                self.vm.write(RACERS+0x484c*i+0x39c, words(3-i))
        uc.reg_write(UC_X86_REG_EAX, self.random if pc == 0x4694e0 else 0x77777777)
        uc.reg_write(UC_X86_REG_ECX, 0xdeadbeef)
        uc.reg_write(UC_X86_REG_EDX, 0xbbbbbbbb)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, vm, site, keys, byte=1, timer=-1., media=1, random=8192, group=2, **state):
        vm.reset()
        self.vm, self.trace, self.media, self.random = vm, [], media, random
        uc = vm.uc
        defaults = dict(last=77, width=5, height=3, credits=1, tracks=6, count=3, track=2)
        for key, address in FIELDS.items():
            vm.write(address, words(state.get(key, defaults.get(key, 0))))
        assert state.keys() <= FIELDS.keys()
        vm.write(STACK, words(0xabcdef01))
        vm.write(0x50de60, bytes(byte if i in keys else 0 for i in range(256)))
        vm.write(0x54f980, struct.pack('<d', timer))
        vm.write(0x563db0, b'\xaa'*64)
        vm.write(0x5daffc, words(RACERS))
        vm.write(RACERS+0x3a0, words(group))
        vm.write(RACERS+0x484c+0x528, words(1))
        vm.write(0x497eb8, words(1, 2, 7, 4, 5, 6, 3))
        uc.emu_start(site, site+5, count=10000)
        assert uc.reg_read(UC_X86_REG_EIP) == site+5 and uc.reg_read(UC_X86_REG_ESP) == STACK
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert read_word(uc, STACK) == 0xabcdef01 and not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPCW) == 0x37f and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        final = [read_word(uc, a) for a in sorted(set(DATA.values()) | set(FIELDS.values()))]
        return dict(accesses=self.trace, final=dict(state=final, status=uc.reg_read(UC_X86_REG_FPSW),
                                                    frame=uc.mem_read(0x563db0, 64).hex(),
                                                    racers=digest(uc.mem_read(RACERS, 0xe000))))

    def compare(self, variants):
        retail = self.engine(None)
        engines = {k: self.engine(v) for k, v in variants.items()}
        cases = []
        for i, (keys, state) in enumerate(fixtures()):
            args = (SITES[i % 2], keys)
            ref = self.observe(retail, *args, **state)
            trace = ref['accesses']
            if ('call', 0x446180, None) in trace:
                assert ('call', 0x4694e0, None) in trace
                sample = state.get('random', 8192) & 0x3fff
                track = 1 + sample * state.get('tracks', 6) // 16384
                assert ('call', 0x457ed0, track) in trace
            cases.append(row(f'{i}-{keys}-{state}', ref, {
                k: self.observe(vm, *args, **state) for k, vm in engines.items()}))
        return cases


def fixtures():
    yield (), {}
    for key in SCANS:
        for byte, last in ((1, 0), (1, key), (2, 77), (255, 77)):
            yield (key,), dict(byte=byte, last=last, pending=int(key in SCANS[-5:]))
    for key in (25, 1, 28):
        for width in (-1, 0, 1, 2, 3, 4, 5, 0x55555556):
            yield (key,), dict(paused=1, screen=1, width=width)
        yield (key,), dict(sound=1, network=2, selection=3)
    for key in (78, 74, 12, 13):
        for value in (-1, 0, 1, 2, 3, 4, 2147483647, -2147483648):
            yield (key,), dict(resolution=value, screen=value)
        for timer in (0., -2., float('nan')):
            yield (key,), dict(timer=timer)
    for key in (28, 200, 208):
        for selection in range(4):
            for extra in ({}, dict(network=4), dict(trial=1), dict(credits=0), dict(demo=1), dict(choice=6)):
                yield (key,), dict(paused=1, selection=selection, **extra)
    for choice in range(9):
        for extra in ({}, dict(result=1), dict(result=1, credits=0), dict(result=1, reset=1),
                      dict(result=1, trial=1), dict(group=4), dict(group=4, split=1),
                      dict(mode=1), dict(limit=1), dict(count=0)):
            yield (28,), dict(choice=choice, camera=3, **extra)
    for keys in ((200,), (208,), (200, 208)):
        for reset in (0, 1):
            yield keys, dict(choice=7, reset=reset)
    for key in (203, 205):
        for music in (-2, -1, 0, 1, 2, 6, 7):
            for extra in (dict(media=0), dict(random=0), dict(random=16383), dict(tracks=0),
                          dict(random=8192, track=1), dict(random=8191, tracks=8)):
                yield (key,), dict(paused=1, selection=3, music=music, **extra)
    for language, key in enumerate((21, 36, 31, 31, 36, 24)):
        for prompt in (0, 1, 2):
            for network in (0, 3, 4):
                for keys in ((key,), (49,), (1,), (key, 49)):
                    yield keys, dict(pending=1, language=language, prompt=prompt,
                                     network=network, phase=language, mode=language % 2)
    for keys in (SCANS, (28, 156), (203, 205), (25, 1), (78, 74), (12, 13), (15, 41)):
        yield keys, dict(paused=1, selection=3, camera=3)


if __name__ == '__main__':
    oracle = Hotkeys()
    run_contract_v2('race-hotkeys-v1', 'decomp/src/input.c', 'decomp/src/game_state.c',
                    '_Game_StateDispatcher', Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('g_resetWord54F978 = g_resetWord54F978 ^ 1;', '1', '2')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                    runtime=locked_conversion(ROOT, oracle.image), check_linked_hook=oracle.linked)
