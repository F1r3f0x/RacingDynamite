"""Differential contract for Game_StateDispatcher (0x172b0)."""
from pathlib import Path
import json
import re
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP,
                               UC_X86_REG_ESP, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from matching_core import Coff
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from port_leaf_contract import build_contract_owner
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x4172b0
EXTENT = 2664
BODY_HASH = 'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2'

SCRATCH = 0x710000
RACERS = 0x712000
PLAYERS = 0x71a000
CAMS = 0x71b000
CONST_ONE = 0x71c000
END = 0x71d000

STRINGS = {
    '??_C@_0BK@JDEI@WAITING?5FOR?5OTHER?5PLAYERS?$AA@': 0x4987dc,
    '??_C@_0BK@FPBN@WARTE?5AUF?5WEITERE?5SPIELER?$AA@': 0x4987c0,
    '??_C@_0BN@PGLL@IN?5ATTESA?5DI?5ALTRI?5GIOCATORI?$AA@': 0x4987a0,
    '??_C@_0BM@HBBN@ESPERANDO?5A?5OTROS?5JUGADORES?$AA@': 0x498784,
    '??_C@_0BI@DONO@VbNTAR?5Pa?5ANDRA?5SPELARE?$AA@': 0x49876c,
    '??_C@_0BL@BGNP@ATTENTE?5DES?5AUTRES?5JOUEURS?$AA@': 0x498750,
    '??_C@_0CH@NNOB@FEL?5VID?5LI_HIDEOBJECT?5HANDLE?5CAR@': 0x4987f8,
}

STATE_GLOBALS = [
    ('main', 0x563db4),
    ('menu_state', 0x5285cc),
    ('menu_sel', 0x5285d0),
    ('load_stage', 0x563bf8),
    ('in_race', 0x563d84),
    ('flag563bf4', 0x563bf4),
    ('mp', 0x527f28),
    ('credits', 0x563d8c),
    ('v54f9c8', 0x54f9c8),
    ('v527f70', 0x527f70),
    ('v5285c8', 0x5285c8),
    ('v4949b8', 0x4949b8),
]


DATA = {
    '??_C@_0BI@DONO@VbNTAR?5Pa?5ANDRA?5SPELARE?$AA@': 0x49876c,
    '??_C@_0BK@FPBN@WARTE?5AUF?5WEITERE?5SPIELER?$AA@': 0x4987c0,
    '??_C@_0BK@JDEI@WAITING?5FOR?5OTHER?5PLAYERS?$AA@': 0x4987dc,
    '??_C@_0BL@BGNP@ATTENTE?5DES?5AUTRES?5JOUEURS?$AA@': 0x498750,
    '??_C@_0BM@HBBN@ESPERANDO?5A?5OTROS?5JUGADORES?$AA@': 0x498784,
    '??_C@_0BN@PGLL@IN?5ATTESA?5DI?5ALTRI?5GIOCATORI?$AA@': 0x4987a0,
    '??_C@_0CH@NNOB@FEL?5VID?5LI_HIDEOBJECT?5HANDLE?5CAR@': 0x4987f8,
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_ChampionshipCredits': 0x552f28,
    '_g_ConfirmationPromptType': 0x601674,
    '_g_CurrentCdTrackNumber': 0x552e54,
    '_g_IsAttractDemoMode': 0x5daff0,
    '_g_IsSplitScreen': 0x55306c,
    '_g_NumRacers': 0x6192f0,
    '_g_RaceTimer_P2': 0x552e48,
    '_g_SystemFonts': 0x552fd0,
    '_g_TimeTrialActive': 0x563da0,
    '_g_cameraTickAccumulator': 0x563bd0,
    '_g_cameraTickTimeElapsed': 0x563d48,
    '_g_cdAudioMediaPresent': 0x50ef4c,
    '_g_fonts': 0x63f2e0,
    '_g_gameFlag': 0x563bf4,
    '_g_gameHeight': 0x563c10,
    '_g_gameHostQuitFlag': 0x5532ac,
    '_g_gameHostRestartFlag': 0x563ce4,
    '_g_gameInRace': 0x525e5c,
    '_g_gameMainState': 0x639394,
    '_g_gameMenuSelected': 0x563d9c,
    '_g_gameMenuState': 0x563c3c,
    '_g_gameMode': 0x527f6c,
    '_g_gameNetworkEventCode': 0x54f97c,
    '_g_gameRaceLoadStage': 0x553290,
    '_g_gameSavedSettings': 0x6393a0,
    '_g_gameSurfaceBuffer': 0x563db0,
    '_g_gameWidth': 0x553000,
    '_g_multiplayerMode': 0x50f9e4,
    '_g_nativeLastFrameTime': 0x49373c,
    '_g_nativeStage': 0x493734,
    '_g_pCarNameHandles': 0x553788,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_raceDeltaTime': 0x563d80,
    '_g_raceExitFlag': 0x563d88,
    '_g_raceNetworkState': 0x552f10,
    '_g_raceOrderingElapsedTime': 0x5285d8,
    '_g_raceOrderingModeFlag': 0x553068,
    '_g_racePauseElapsedMilliseconds': 0x525e48,
    '_g_racePaused': 0x494990,
    '_g_raceTime': 0x553090,
    '_g_stateDispatcherNumeric': 0x4797d0,
    '_g_subTickAccumulator': 0x54f9a0,
    '_g_cdCheckLastTime': 0x4949a0,
    '_g_raceLoadCompleted': 0x4949b8,
    '_g_raceExitRequested': 0x527f70,
    '_g_racePausePending': 0x5285c8,
    '_g_raceActiveFlag': 0x54f9c8,
    '_g_raceCountdownClearedFlag': 0x553070,
    '_g_ghostDisabledFlag': 0x5530b8,
    '_g_raceActiveRacerCount': 0x553280,
    '_g_raceConfirmDialogActive': 0x5532b0,
    '_g_raceCountdownSkipFlag': 0x5532c8,
    '_g_raceAudioMixEnabled': 0x5daff8,
}

CALLS = {
    '_Audio_CheckCDMediaPresent': 0x457b50,
    '_Audio_InitCDTracks': 0x457da0,
    '_Audio_IsCDPlaying': 0x457b10,
    '_Audio_MixCallback': 0x457890,
    '_Audio_PlayCDTrack': 0x457ed0,
    '_Font_DrawText': 0x456660,
    '_Game_ProcessCDPrompt': 0x4182d0,
    '_Game_ProcessNetworkHostEvents': 0x417d20,
    '_Gfx_SurfaceRestoreDispatch': 0x456c50,
    '_Input_PollNative': 0x455ef0,
    '_Input_ProcessRaceHotkeys': 0x420eb0,
    '_Log_Printf': 0x45b5c0,
    '_Menu_InitMenuData': 0x4029a0,
    '_Menu_ReceiveRaceState': 0x40d7a0,
    '_Menu_SendRaceState': 0x40e0a0,
    '_Menu_Shutdown': 0x4038f0,
    '_Menu_Tick': 0x402c00,
    '_Menu_WaitForLoadReady': 0x40d3d0,
    '_Menu_WaitForStartReady': 0x40d5c0,
    '_Network_CloseSession': 0x459e10,
    '_Race_DrawConfirmDialog': 0x438880,
    '_Race_DrawPauseMenu': 0x4383b0,
    '_Race_LoadStage1': 0x418b70,
    '_Race_LoadStage2': 0x418be0,
    '_Race_LoadStage3': 0x418c40,
    '_Race_PresentScreenThunk': 0x43e6c0,
    '_Race_ResetRacerTiming': 0x41f8f0,
    '_Race_UpdateWrongWayWarning': 0x43edf0,
    '_Timer_GetDeltaTime': 0x420c00,
    '__ftol': 0x46950c,
    '_sprintf': 0x469580,
    '_Race_Teardown': 0x420870,
    '_Race_UpdateCountdown': 0x420d10,
    '_Input_DispatchActiveControl': 0x420e60,
    '_Race_StepPhysicsFrame': 0x422680,
    '_Race_UpdateRacerMidpoint': 0x427d70,
    '_Race_DispatchVehicleEffects': 0x42bc20,
    '_Race_UpdateSceneryParticles': 0x434190,
    '_Race_UpdateWeatherBounds': 0x434580,
    '_Race_UpdateVehicleVisualEffects': 0x435350,
    '_PosAnim_UpdatePlayback': 0x4357a0,
    '_Race_ResetVehicleToRoad': 0x435910,
    '_Race_RenderViewportFrame': 0x436990,
    '_Race_UpdateChaseCamera': 0x43c910,
    '_Race_UpdateVehicleObjects': 0x43d540,
    '_Input_PollJoystickControls': 0x441390,
    '_Race_UpdateVehicleTransitionParent': 0x442ec0,
    '_Race_SpawnPeriodicExhaustParticles': 0x444450,
    '_Race_UpdateGhostMotion': 0x445940,
    '_Lisa_RemoveObjectFromCell': 0x447150,
}


class DispatcherOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest_bytes(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)
        # Find exact sprintf VA from call inside 0x4172b0? Skip unused hooks.
        self.ret_values = {}

    def _hook(self, name):
        def fn(uc, pc, sz, data):
            esp = uc.reg_read(UC_X86_REG_ESP)
            ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
            self.trace.append(name)
            uc.reg_write(UC_X86_REG_EIP, ret)
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
            uc.reg_write(UC_X86_REG_EAX, self.ret_values.get(name, 0))
        return fn

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(SCRATCH, bytes(END - SCRATCH), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        hooks = {va: self._hook(name) for name, va in self.calls.items() if name not in ('__ftol', '_sprintf')}
        add_scoped_code_hooks(vm.uc, hooks)
        return vm

    def observe(self, vm, original, *, main_state=0, menu_state=0, menu_sel=0,
                load_stage=0, in_race=0, rets=None):
        vm.reset()
        uc = vm.uc
        self.trace = []
        self.ret_values = dict(rets or {})
        vm.write(CONST_ONE, struct.pack('<d', 1.0))
        vm.write(self.data['_g_gameMainState'], words(main_state))
        vm.write(self.data['_g_gameMenuState'], words(menu_state))
        vm.write(self.data['_g_gameMenuSelected'], words(menu_sel))
        vm.write(self.data['_g_gameRaceLoadStage'], words(load_stage))
        vm.write(self.data['_g_gameInRace'], words(in_race))
        vm.write(self.data['_g_gameFlag'], words(1))
        vm.write(self.data['_g_ChampionshipCredits'], words(0))
        vm.write(self.data['_g_raceActiveFlag'], words(9))
        vm.write(self.data['_g_raceExitRequested'], words(9))
        vm.write(self.data['_g_racePausePending'], words(9))
        vm.write(self.data['_g_raceLoadCompleted'], words(9))
        vm.write(self.data['_g_multiplayerMode'], words(5))
        vm.write(STACK, words(STOP))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults, f'original={original} faults={faults} eip={hex(uc.reg_read(UC_X86_REG_EIP))}'
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        final = {
            'ret': uc.reg_read(UC_X86_REG_EAX),
            'main': struct.unpack('<i', uc.mem_read(self.data['_g_gameMainState'], 4))[0],
            'menu_state': struct.unpack('<i', uc.mem_read(self.data['_g_gameMenuState'], 4))[0],
            'menu_sel': struct.unpack('<i', uc.mem_read(self.data['_g_gameMenuSelected'], 4))[0],
            'load_stage': struct.unpack('<i', uc.mem_read(self.data['_g_gameRaceLoadStage'], 4))[0],
            'in_race': struct.unpack('<i', uc.mem_read(self.data['_g_gameInRace'], 4))[0],
            'flag563bf4': struct.unpack('<i', uc.mem_read(self.data['_g_gameFlag'], 4))[0],
            'credits': struct.unpack('<i', uc.mem_read(self.data['_g_ChampionshipCredits'], 4))[0],
            'mp': struct.unpack('<i', uc.mem_read(self.data['_g_multiplayerMode'], 4))[0],
        }
        return dict(final=final, accesses=self.trace)

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in fixtures():
            orig = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


def digest_bytes(b):
    import hashlib
    return hashlib.sha256(b).hexdigest()


def fixtures():
    yield 'idle', dict()
    yield 'cd-prompt', dict(main_state=2)
    yield 'menu-init-fail', dict(main_state=1, rets={'_Menu_InitMenuData': 0})
    yield 'menu-init-ok-tick-0', dict(main_state=1, rets={'_Menu_InitMenuData': 1, '_Menu_Tick': 0})
    yield 'menu-tick-start-race', dict(menu_state=1, rets={'_Menu_Tick': 2, '_Menu_Shutdown': 1})
    yield 'menu-tick-exit', dict(menu_state=1, rets={'_Menu_Tick': 3, '_Menu_Shutdown': 1})
    yield 'load-stage-1', dict(load_stage=1, in_race=1)
    yield 'load-stage-2', dict(load_stage=2, in_race=1)
    yield 'load-stage-3', dict(load_stage=3, in_race=0)


def resolve_const_one_symbol(owner):
    if '--owner-manifest' in sys.argv:
        idx = sys.argv.index('--owner-manifest')
        manifest_path = Path(sys.argv[idx + 1]).resolve()
    else:
        manifest_path = build_contract_owner(ROOT, owner)
        sys.argv.extend(['--owner-manifest', str(manifest_path)])
    manifest = json.loads(manifest_path.read_bytes())
    coff = Coff((ROOT / manifest['objects'][owner]['object']).read_bytes())
    _, refs = coff.function('_Game_StateDispatcher')
    temps = {name for _, name, kind in refs if kind == 6 and re.fullmatch(r'\$T\d+', name)}
    if len(temps) != 1:
        raise ValueError(f'Expected exactly one $T literal relocation, got {sorted(temps)}')
    tname, = temps
    entries = [s for s in coff.symbols.values() if s['name'] == tname and s['section'] > 0]
    if len(entries) != 1:
        raise ValueError(f'Missing or ambiguous COFF definition for {tname}')
    sec = coff.sections[entries[0]['section'] - 1]
    off = entries[0]['value']
    if sec['data'][off:off + 8] != struct.pack('<d', 1.0):
        raise ValueError(f'{tname} does not contain binary64 1.0')
    return tname


if __name__ == '__main__':
    oracle = DispatcherOracle()
    owner = 'decomp/src/game_state.c'
    oracle.data[resolve_const_one_symbol(owner)] = CONST_ONE
    run_contract_v2(
        'game-state-dispatcher-v1', owner, owner, '_Game_StateDispatcher',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('    }\n    return 0;\n\nexit_game:', 'return 0;', 'return 1;')},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
