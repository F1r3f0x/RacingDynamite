"""Differential contract for Race_RenderViewportFrame (race_viewport.c)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x436990
EXTENT = 5784
BODY_HASH = '0d38d70605aef2b37d3ba6193ad2b757f68cf56027a13d4fbca01519de91496f'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x76a000
CFGS = 0x76a200
CAM = 0x76a600
DESCS = 0x76a800
ROAD = 0x76aa00
SEG = 0x76b800
SPRITES = 0x76b900
END = 0x76c000

RACER_STRIDE = 0x484c
PLAYER_STRIDE = 0x4c
CFG_STRIDE = 0xc8

DATA = {
    '_g_CameraAngleX': 0x6192f8,
    '_g_CameraAngleY': 0x619318,
    '_g_CameraPosX': 0x5532c0,
    '_g_CameraPosY': 0x5532b8,
    '_g_CameraPosZ': 0x553288,
    '_g_CinematicCameraAngleState': 0x563d20,
    '_g_CurrentTrackIndex': 0x552fc4,
    '_g_IsSplitScreen': 0x55306c,
    '_g_NumRacers': 0x6192f0,
    '_g_PlayerCarChoice': 0x5530a8,
    '_g_RaceTimer': 0x54f980,
    '_g_RaceTimer_P2': 0x552e48,
    '_g_ScreenSizeSetting': 0x527f28,
    '_g_SplitScreenMode': 0x552f58,
    '_g_TrackFlybyCameras': 0x498538,
    '_g_TrackSegmentTable': 0x552e40,
    '_g_gameHeight563C10': 0x563c10,
    '_g_gameStateArray54F920': 0x54f920,
    '_g_gameSurfaceBuffer563DB0': 0x563db0,
    '_g_gameSysGfxHandles': 0x54f960,
    '_g_gameWidth553000': 0x553000,
    '_g_leaderVehicle4949A4': 0x4949a4,
    '_g_lisaCamera': 0x63c5f0,
    '_g_lisaDrawCommands': 0x63c5bc,
    '_g_lisaVisibilityRegion': 0x63c5d8,
    '_g_menuRasterContext': 0x498730,
    '_g_pActiveTAB': 0x563be4,
    '_g_pCarNameHandles553788': 0x553788,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pSysGfxSpriteTable': 0x563c58,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_pVehicleConfigs': 0x5daff4,
    '_g_raceExitFlag563D88': 0x563d88,
    '_g_raceOrderingElapsedTime5285D8': 0x5285d8,
    '_g_racePaused': 0x494990,
    '_g_raceTrialLimitFlag563C60': 0x563c60,
    '_g_resetMusicVolume552F4C': 0x552f4c,
    '_g_resetShake527F40': 0x527f40,
    '_g_resetWord525E2C': 0x525e2c,
    '_g_resultsState601664': 0x601664,
    '_g_variable5532B0': 0x5532b0,
    '_g_viewportAngleMaximum': 0x47a5b8,
    '_g_viewportAngleZero': 0x47a5a8,
    '_g_viewportBlinkBegin': 0x47a5f0,
    '_g_viewportBlinkEnd': 0x47a5f8,
    '_g_viewportBlinkScale': 0x47a600,
    '_g_viewportDebugFlags': 0x563bec,
    '_g_viewportDebugMode': 0x563c14,
    '_g_viewportFinishThreshold': 0x47a5c0,
    '_g_viewportFlybyAmplitude': 0x47a5d0,
    '_g_viewportFlybyAngleScale': 0x47a5e0,
    '_g_viewportFlybyDegrees': 0x47a5d8,
    '_g_viewportFlybyPhaseScale': 0x47a5c8,
    '_g_viewportFrozenAngles': 0x553098,
    '_g_viewportFrozenPosition': 0x54f9d8,
    '_g_viewportFullTurn': 0x47a5b0,
    '_g_viewportNegativeAngleScale': 0x47a598,
    '_g_viewportOrbitDistance': 0x47a580,
    '_g_viewportOrbitHeight': 0x47a588,
    '_g_viewportPositiveAngleScale': 0x47a5e8,
    '_g_viewportQuarterTurn': 0x47a5a0,
    '_g_viewportTrackBackground': 0x497ed8,
    '_g_viewportTrackedRacer': 0x563c5c,
    '_g_viewportTrackingOffsets': 0x563c40,
    '_g_viewportWaveStep': 0x47a578,
}

CALLS = {
    '_Race_SaveGhostAndStandings': 0x4222b0,
    '_Race_ExecuteRasterCommands': 0x438030,
    '_Race_UpdateLeader': 0x438050,
    '_Race_DrawTransitionWave': 0x438210,
    '_Race_UpdateResultsUi': 0x438a60,
    '_Race_DrawDebugCoords': 0x43ec70,
    '_Race_DrawPlayerHud': 0x43ef30,
    '_Lisa_RenderScene': 0x4466d0,
    '_Lisa_MoveDynamicObject': 0x446eb0,
    '_Lisa_RemoveObjectFromCell': 0x447150,
    '_Gfx_DrawDispatch': 0x456d20,
    '__ftol': FTOL,
}

CASES = [
    ('track5-paused-clear-and-wave', dict(track=5, sec=0x20, paused=1, wave_on=1)),
    ('track3-interval-and-alt-cam', dict(track=3, sec=0x05, alt_cam=1, timer=10.0)),
    ('track2-sky-strip-split-orbit', dict(track=2, split=1, split_mode=0, orbit=1, heading=1.2)),
    ('track1-negative-sec', dict(track=1, sec=-0x75, timer=50.0, timer_p2=80.0)),
    ('track0-sec-80-and-border', dict(track=0, sec=0x80, screen_size=0, trial=1, music_vol=2)),
    ('track4-sec-10-and-results', dict(track=4, sec=10, timer=130.0, r0_done=1, cine=0)),
    ('finish-leader-update-and-fallback', dict(track=0, timer=130.0, r0_done=1, cine=3, leader_rc=2, n_racers=1)),
    ('finish-leader-normal', dict(track=0, timer=130.0, r0_done=1, cine=3, leader_rc=0, n_racers=2)),
    ('debug-mode-1-track', dict(track=0, dbg=1, dbg_mode=1, dbg_flags=7)),
    ('debug-mode-2-live-and-freeze', dict(track=0, dbg=1, dbg_mode=2, r0_crash=0)),
    ('debug-mode-2-frozen-restore', dict(track=0, dbg=1, dbg_mode=2, r0_crash=1)),
    ('split-screen-mode-1-borders', dict(track=0, split=1, split_mode=1, screen_size=0)),
]


class ViewportOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, delta=2.0, track=0, sec=10, paused=0, wave_on=0,
                alt_cam=0, split=0, split_mode=0, orbit=0, heading=0.3,
                timer=5.0, timer_p2=0.0, screen_size=1, trial=0, music_vol=10,
                r0_done=0, cine=0, leader_rc=0, n_racers=1, dbg=0, dbg_mode=0,
                dbg_flags=0, r0_crash=0):
        vm.reset()
        uc = vm.uc
        events = []
        hooks = []

        def hook_ret(addr, fn):
            def cb(uc_, a, s, _):
                sp_ = uc_.reg_read(UC_X86_REG_ESP)
                ret = struct.unpack('<I', bytes(uc_.mem_read(sp_, 4)))[0]
                rc = fn(uc_, sp_)
                if rc is not None:
                    uc_.reg_write(UC_X86_REG_EAX, rc & 0xffffffff)
                uc_.reg_write(UC_X86_REG_ESP, sp_ + 4)
                uc_.reg_write(UC_X86_REG_EIP, ret)
            hooks.append(uc.hook_add(4, cb, begin=addr, end=addr))

        def rec(name, fmt='', rc=0):
            def fn(uc_, sp_):
                if fmt:
                    args = struct.unpack('<' + fmt, bytes(uc_.mem_read(sp_ + 4, struct.calcsize('<' + fmt))))
                    events.append((name, *args))
                else:
                    events.append((name,))
                return rc
            return fn

        def do_draw(uc_, sp_):
            h, ppos, tr = struct.unpack('<3I', bytes(uc_.mem_read(sp_ + 4, 12)))
            px, py = struct.unpack('<2i', bytes(uc_.mem_read(ppos, 8)))
            events.append(('gfx', h, px, py, tr))
            return 0

        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x563db0, b'\x55' * (16 * 16))
        vm.write(ROAD, struct.pack('<12i', 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0))
        vm.write(SEG, struct.pack('<6i', 9, 0, 0, 12, 0, 0))
        vm.write(SPRITES, struct.pack('<4i', 0, 0, 2, 3))

        for i in range(2):
            ra = RACERS + i * RACER_STRIDE
            pa = PLAYERS + i * PLAYER_STRIDE
            cf = CFGS + i * CFG_STRIDE
            vm.write(ra + 0x00, struct.pack('<3d', 10.0 + i, 20.0 + i, 30.0 + i))
            vm.write(ra + 0xf8, struct.pack('<d', heading))
            vm.write(ra + 0x354, struct.pack('<3i', r0_crash if i == 0 else 0, 0, 0))
            vm.write(ra + 0x364, struct.pack('<i', sec if i == 0 else 0))
            vm.write(ra + 0x528, struct.pack('<i', r0_done))
            vm.write(ra + 0x5a4, struct.pack('<i', alt_cam))
            vm.write(ra + 0x5d4, struct.pack('<i', 3))
            vm.write(pa + 0x2c, struct.pack('<4i', 0, 0, 4, 2))
            if i == 1:
                vm.write(pa + 0x2c, struct.pack('<4i', 4, 0, 8, 2))
            vm.write(cf + 0x00, struct.pack('<d', 1.0))
            vm.write(cf + 0x30, struct.pack('<4d', 2.0, 3.0, 4.0, 5.0))
            vm.write(cf + 0x58, struct.pack('<dd', 3.5, 42.9))
            vm.write(cf + 0x68, struct.pack('<8d', 10.0, 20.0, 30.0, 40.0, 50.0, 60.0, 70.0, 80.0))

        vm.write(DESCS + n_racers * 32 + 0x1c, struct.pack('<i', 0))
        vm.write(DESCS + n_racers * 32 + 32 + 0x1c, struct.pack('<i', 1))

        vm.write(0x63c5f0, struct.pack('<I', CAM))
        vm.write(0x63c5bc, struct.pack('<I', 0x1234))
        vm.write(0x563be4, struct.pack('<I', 0x5678))
        vm.write(0x63c5d8, struct.pack('<i', 0))
        vm.write(0x553788, struct.pack('<I', DESCS))
        vm.write(0x552ffc, struct.pack('<I', PLAYERS))
        vm.write(0x5daffc, struct.pack('<I', RACERS))
        vm.write(0x5daff4, struct.pack('<I', CFGS))
        vm.write(0x552f60, struct.pack('<I', ROAD))
        vm.write(0x552e40, struct.pack('<I', SEG))
        vm.write(0x563c58, struct.pack('<I', SPRITES))
        vm.write(0x54f960, struct.pack('<4i', 101, 102, 103, 104))
        vm.write(0x553000, struct.pack('<i', 8))
        vm.write(0x563c10, struct.pack('<i', 4))
        vm.write(0x552fc4, struct.pack('<i', track))
        vm.write(0x4949a4, struct.pack('<i', 0))
        vm.write(0x494990, struct.pack('<i', paused))
        vm.write(0x55306c, struct.pack('<i', split))
        vm.write(0x552f58, struct.pack('<i', split_mode))
        vm.write(0x527f28, struct.pack('<i', screen_size))
        vm.write(0x563c60, struct.pack('<i', trial))
        vm.write(0x552f4c, struct.pack('<i', music_vol))
        vm.write(0x563d88, struct.pack('<i', 0))
        vm.write(0x54f980, struct.pack('<d', timer))
        vm.write(0x552e48, struct.pack('<d', timer_p2))
        vm.write(0x5530a8, struct.pack('<i', 0))
        vm.write(0x563d20, struct.pack('<i', cine))
        vm.write(0x6192f0, struct.pack('<i', n_racers))
        vm.write(0x5285d8, struct.pack('<d', 12.0))
        vm.write(0x5532b0, struct.pack('<i', dbg))
        vm.write(0x563c14, struct.pack('<i', dbg_mode))
        vm.write(0x563bec, struct.pack('<I', dbg_flags))
        vm.write(0x563c5c, struct.pack('<i', 0))
        vm.write(0x563c40, struct.pack('<3d', 1.0, 2.0, 3.0))
        vm.write(0x54f9d8, struct.pack('<3i', 11, 22, 33))
        vm.write(0x553098, struct.pack('<3i', 44, 55, 66))
        vm.write(0x5532c0, struct.pack('<d', 100.0))
        vm.write(0x5532b8, struct.pack('<d', 200.0))
        vm.write(0x553288, struct.pack('<d', 300.0))
        vm.write(0x6192f8, struct.pack('<d', 0.5))
        vm.write(0x619318, struct.pack('<d', 0.25))
        vm.write(0x525e2c, struct.pack('<f', 0.5))
        vm.write(0x527f40, struct.pack('<2i', 5, 120))
        vm.write(0x54f920 + 12, struct.pack('<I', wave_on))
        vm.write(0x54f920 + 20, struct.pack('<I', orbit))

        hook_ret(0x4222b0, rec('ghost_save'))
        hook_ret(0x438030, rec('raster', 'I'))
        hook_ret(0x438050, rec('leader', rc=leader_rc))
        hook_ret(0x438210, rec('wave', 'i'))
        hook_ret(0x438a60, rec('results'))
        hook_ret(0x43ec70, rec('dbg_coords'))
        hook_ret(0x43ef30, rec('hud', 'ii'))
        hook_ret(0x4466d0, rec('render'))
        hook_ret(0x446eb0, rec('move_obj', 'I'))
        hook_ret(0x447150, rec('vis_obj', 'I'))
        hook_ret(0x456d20, do_draw)

        sp = STACK
        vm.write(sp, words(STOP) + struct.pack('<d', delta))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
        for h in hooks:
            uc.hook_del(h)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        cb = bytes(uc.mem_read(CAM, 0xb0))
        return dict(
            final=dict(
                fb=hashlib.sha256(bytes(uc.mem_read(0x563db0, 32))).hexdigest(),
                cam_d=[round(struct.unpack_from('<d', cb, o)[0], 6) for o in (0x00, 0x08, 0x10, 0x18, 0x20, 0x30, 0x80)],
                cam_i=[struct.unpack_from('<i', cb, o)[0] for o in (0x38, 0x70, 0x74, 0x78, 0x7c, 0x88, 0x9c, 0xa4)],
                shake=list(struct.unpack('<2i', bytes(uc.mem_read(0x527f40, 8)))),
                timer=round(struct.unpack('<d', bytes(uc.mem_read(0x54f980, 8)))[0], 6),
                music_vol=struct.unpack('<i', bytes(uc.mem_read(0x552f4c, 4)))[0],
                exit_flag=struct.unpack('<i', bytes(uc.mem_read(0x563d88, 4)))[0],
                vis=struct.unpack('<i', bytes(uc.mem_read(0x63c5d8, 4)))[0],
                frozen_pos=list(struct.unpack('<3i', bytes(uc.mem_read(0x54f9d8, 12)))),
                frozen_ang=list(struct.unpack('<3i', bytes(uc.mem_read(0x553098, 12)))),
                cine=struct.unpack('<i', bytes(uc.mem_read(0x563d20, 4)))[0],
                leader=struct.unpack('<i', bytes(uc.mem_read(0x4949a4, 4)))[0],
                results_state=struct.unpack('<I', bytes(uc.mem_read(0x601664, 4)))[0],
            ),
            accesses=events,
        )

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in CASES:
            orig = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


if __name__ == '__main__':
    oracle = ViewportOracle()
    owner = 'decomp/src/race_viewport.c'
    run_contract_v2(
        'race-viewport-main-v1', owner, owner, '_Race_RenderViewportFrame',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '            g_raceExitFlag563D88 = 2;',
            '= 2;',
            '= 1;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
