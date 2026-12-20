"""Differential contract for Race_UpdateVehiclePhysics (race_physics_tick.c)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_ST0
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x424570
EXTENT = 9258
BODY_HASH = 'd1c6cac135cbc30761ba7660d81ae4b69d587775587f7b743d4968c5f97df321'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x76a000
CAMERAS = 0x76a200
CARS_DESC = 0x76a800
WHEEL_SRC = 0x76b000
WHEEL_GEOM = 0x76b400
PKT_BUF = 0x76b800
SPECIAL_BUF = 0x76b900
GROUND_BUF = 0x76ba00
SOURCES = 0x76bc00
POS_DESCS = 0x76bd00
PLC_BUF = 0x76be00
PARTICLE_SCRATCH = 0x76c000
END = 0x76d000

RACER_STRIDE = 0x484c
PLAYER_STRIDE = 0x4c
CAM_STRIDE = 0x1d0

DATA = {
    '_g_CameraShakeActive': 4803040,
    '_g_CinematicCameraAngleState': 0x563d20,
    '_g_CurrentTrackIndex': 5582788,
    '_g_IsSplitScreen': 0x55306c,
    '_g_NumRacers': 6394608,
    '_g_RaceTimer': 0x54f980,
    '_g_TrackSplineCount': 0x5287f8,
    '_g_gameMode527F6C': 0x527f6c,
    '_g_gameSavedSettings': 6525856,
    '_g_ghostCarModels5DB000': 0x5db000,
    '_g_ghostWheelModels552E60': 0x552e60,
    '_g_ghostWheelOffsetX5533B0': 0x5533b0,
    '_g_ghostWheelOffsetZ553300': 0x553300,
    '_g_leaderDebounceTimer4949A8': 0x4949a8,
    '_g_pActivePLC': 5568972,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pRaceCarDescriptors5DB02C': 0x5db02c,
    '_g_pRaceWheelModelGeometry563DA4': 0x563da4,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_physicsAiGrip': 4823344,
    '_g_physicsAirTurnScale': 4693184,
    '_g_physicsAngleStep': 4693168,
    '_g_physicsAsinMaximum': 4693152,
    '_g_physicsAsinMinimum': 4693160,
    '_g_physicsContactRange': 4693080,
    '_g_physicsCrashLoss': 4693240,
    '_g_physicsDegrees': 4693208,
    '_g_physicsDegreesTenths': 4693216,
    '_g_physicsFixedScale': 4693232,
    '_g_physicsGroundGrip': 4813520,
    '_g_physicsHalf': 4693112,
    '_g_physicsImpactRange': 4693088,
    '_g_physicsImpactRangeFour': 4693256,
    '_g_physicsLandingLoss': 4693312,
    '_g_physicsMaximumGround': 4693136,
    '_g_physicsMinimumGround': 4693144,
    '_g_physicsMinimumSpeed': 4693248,
    '_g_physicsModelGrip': 4793176,
    '_g_physicsNegativeAngleStep': 4693176,
    '_g_physicsNegativeThree': 4693280,
    '_g_physicsOne': 4693328,
    '_g_physicsParticleBias': 4693288,
    '_g_physicsParticleReverse': 4693296,
    '_g_physicsParticleSecondBias': 4693304,
    '_g_physicsParticleVerticalScale': 4693336,
    '_g_physicsQuarter': 4693128,
    '_g_physicsRayHeight': 4693064,
    '_g_physicsRecordMessages': 4821608,
    '_g_physicsRollLimit': 4693224,
    '_g_physicsSourceRange': 4693072,
    '_g_physicsSpinStep': 4693192,
    '_g_physicsSupportMargin': 4693104,
    '_g_physicsSuspensionBias': 4693120,
    '_g_physicsThree': 4693272,
    '_g_physicsTrackHeightTolerance': 4693096,
    '_g_physicsTransformSoundCooldown': 6394624,
    '_g_physicsTurn': 4693200,
    '_g_physicsTwo': 4693264,
    '_g_physicsWheelScale': 4693320,
    '_g_posAnimatedDescriptors': 5568776,
    '_g_raceAiModelRankIndex': 0x499a90,
    '_g_raceGhostStyleScores': 0x492a08,
    '_g_raceNetworkState': 5582608,
    '_g_raceParticleScratch': 0x639330,
    '_g_raceRoadResetMeshError': 0x499248,
    '_g_raceSceneryParticleSources': 5398124,
    '_g_raceSmokeFrames': 0x497ff8,
    '_g_raceTime553090': 0x553090,
    '_g_raceTrackBestTimeWords': 5568944,
    '_g_raceTrackStyle563CE8': 0x563ce8,
    '_g_raceWeatherParticleCount552F78': 5582712,
    '_g_raceWheelGeometryScratch': 0x5537d0,
    '_g_resetShake527F40': 0x527f40,
    '_g_resetWord5285D0': 0x5285d0,
    '_g_variable553280': 0x553280,
}

CALLS = {
    '_Menu_RaycastSpatialGrid': 0x412fc0,
    '_Race_ResetVehicleMesh': 0x4269a0,
    '_Race_QueryGroundSurface': 0x427dc0,
    '_Race_FindGroundTriangle': 0x428730,
    '_Race_PublishSceneryParticle': 0x434380,
    '_Race_PlaySpatialSound': 0x43e710,
    '_Race_AddNotification': 0x441170,
    '_Random_GetUnitFloat': 0x446180,
    '_Lisa_SetDynamicObjectMesh': 0x447070,
    '_Log_Printf': 0x45b5c0,
    '__ftol': FTOL,
    '_sprintf': 0x4695c0,
    '__CIasin': 0x469652,
    '_exit': 0x4697e0,
    '__CIfmod': 0x46991a,
}

CASES = [
    ('normal-player-grip-and-tilt', dict(racer=0, mat=2, sec=10, style=1, pkind=0, model=2, stage=0, lap=0)),
    ('ai-grip-and-quarter-stage-1', dict(racer=1, mat=4, sec=12, style=2, pkind=1, model=3, stage=0, lap=0, track_cnt=40)),
    ('half-scale-fallback-raycast', dict(racer=0, mat=22, sec=10, style=0, pkind=0, model=0)),
    ('negative-material-reuses-prev', dict(racer=0, mat=-1, sec=5, prev_mat=3)),
    ('lap-record-and-track-record-en', dict(racer=0, mat=2, sec=0, prev_sec=-39, stage=3, lap=2, track_cnt=40, lang=0, lap_time=10.0, best_lap=20.0, total_time=50.0, best_track=100.0)),
    ('lap-record-split-fr', dict(racer=1, mat=2, sec=0, prev_sec=-39, stage=3, lap=2, track_cnt=40, split=1, lang=5, lap_time=10.0, best_lap=20.0, total_time=50.0, best_track=100.0)),
    ('wall-mat-51-above-and-below', dict(racer=0, mat=0x51, y=5.0)),
    ('ground-query-event-1-crash', dict(racer=0, mat=2, src_cnt=1, ground_code=0x12d, rand=0.25, speed=20.0)),
    ('ground-query-event-2-sound', dict(racer=0, mat=2, src_cnt=1, ground_code=0x12e, cooldown=0, y=10.0, rand=0.5)),
    ('ground-query-event-3-transform', dict(racer=0, mat=2, src_cnt=1, ground_code=0x12f)),
    ('ground-query-impact-3', dict(racer=0, mat=2, src_cnt=1, ground_code=0x130)),
    ('spin-timer-fmod-and-finish-spin', dict(racer=0, mat=2, spin=80, roll=0.2)),
    ('mesh-restore-at-limit-200', dict(racer=0, mat=2, timer558=199, rand=0.0, mesh_err=0, speed=15.0)),
    ('mesh-restore-blocked-by-other', dict(racer=0, mat=2, timer558=199, n_racers=2, other_near=1)),
    ('network-mode-2-skips-event-write', dict(racer=0, mat=2, net=2, src_cnt=1, ground_code=0x130)),
]


class PhysicsTickOracle:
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

    def observe(self, vm, original, racer=0, mat=2, prev_mat=1, sec=5, prev_sec=5,
                style=0, pkind=0, model=0, stage=0, lap=0, track_cnt=40, split=0, mode=0,
                track_idx=0, lang=0, lap_time=30.0, best_lap=20.0, total_time=90.0, best_track=50.0,
                src_cnt=0, ground_code=0, cooldown=5, y=10.0, speed=12.0, spin=0, roll=0.0,
                timer558=0, rand=0.25, mesh_err=0, n_racers=1, other_near=0, net=0):
        vm.reset()
        uc = vm.uc
        events = []
        hooks = []
        ray_calls = [0]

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

        def do_ray(uc_, sp_):
            x, ry, z = struct.unpack('<3i', bytes(uc_.mem_read(sp_ + 4, 12)))
            idx = ray_calls[0]
            ray_calls[0] += 1
            h = 4 + (idx % 4)
            pkt = struct.pack('<16i',
                              mat, 0, 2, 0,
                              0, h, 0,
                              10, h, 0,
                              0, 0, 10,
                              0, sec, 7 + idx)
            uc_.mem_write(PKT_BUF, pkt)
            events.append(('ray', x, ry, z, mat))
            return PKT_BUF

        def do_special(uc_, sp_):
            args = struct.unpack('<5i', bytes(uc_.mem_read(sp_ + 4, 20)))
            events.append(('special', *args))
            uc_.mem_write(SPECIAL_BUF, struct.pack('<i', 0))
            return SPECIAL_BUF

        def do_ground(uc_, sp_):
            args = struct.unpack('<4i', bytes(uc_.mem_read(sp_ + 4, 16)))
            events.append(('ground', *args))
            uc_.mem_write(GROUND_BUF, struct.pack('<i', ground_code))
            return GROUND_BUF

        def do_particle(uc_, sp_):
            ptr = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            words_p = struct.unpack('<23i', bytes(uc_.mem_read(ptr, 23 * 4)))
            events.append(('particle', *words_p[:15], words_p[16], words_p[19], words_p[22]))
            return 0

        def do_sound(uc_, sp_):
            args = struct.unpack('<7i2f', bytes(uc_.mem_read(sp_ + 4, 36)))
            events.append(('sound', *args[:7], round(args[7], 2), round(args[8], 2)))
            return 0

        def do_notify(uc_, sp_):
            ptr, dur, yoff, target = struct.unpack('<4i', bytes(uc_.mem_read(sp_ + 4, 16)))
            raw_s = bytes(uc_.mem_read(ptr, 64)).split(b'\x00', 1)[0]
            events.append(('notify', raw_s.decode('ascii', 'replace'), dur, yoff, target))
            return 0

        def do_transform(uc_, sp_):
            ridx, = struct.unpack('<i', bytes(uc_.mem_read(sp_ + 4, 4)))
            events.append(('transform', ridx))
            return 0

        def do_set_mesh(uc_, sp_):
            args = struct.unpack('<7I', bytes(uc_.mem_read(sp_ + 4, 28)))
            events.append(('set_mesh', args[0] - CARS_DESC, args[1], args[2], args[3], args[4], args[5], args[6]))
            return mesh_err

        def do_log(uc_, sp_):
            ptr = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            events.append(('log', ptr))
            return 0

        def do_exit(uc_, sp_):
            code, = struct.unpack('<i', bytes(uc_.mem_read(sp_ + 4, 4)))
            events.append(('exit', code))
            return 0

        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(WHEEL_SRC, struct.pack('<8i', 2, 0, 1, 2, 3, 4, 5, 6))
        for w in range(4):
            vm.write(WHEEL_GEOM + (model * 4 + w) * 0x10, struct.pack('<4i', 2, 0, 0, 0))
            vm.write(0x552e60 + (model * 4 + w) * 4, struct.pack('<I', WHEEL_SRC))
            vm.write(0x5533b0 + (model * 4 + w) * 4, struct.pack('<i', 100 + w))
            vm.write(0x553300 + (model * 4 + w) * 4, struct.pack('<i', 200 + w))
        vm.write(0x5db000 + model * 4, struct.pack('<I', WHEEL_SRC))

        if src_cnt:
            vm.write(SOURCES, struct.pack('<4i', 0, 0, 0, 1))
            vm.write(POS_DESCS, struct.pack('<8i', 0, 10, 10, 20, 0, 0, 0, 0))
            vm.write(PLC_BUF, struct.pack('<5i', 0, 0, 0, 0, 0))

        ra = RACERS + racer * RACER_STRIDE
        pa = PLAYERS + racer * PLAYER_STRIDE
        ca = CAMERAS + racer * CAM_STRIDE
        vm.write(ra + 0x00, struct.pack('<3d', 10.0, y, 20.0))
        vm.write(ra + 0x20, struct.pack('<d', speed))
        vm.write(ra + 0x48, struct.pack('<dd', 12.0, 22.0))
        vm.write(ra + 0xf8, struct.pack('<d', 0.25))
        vm.write(ra + 0x108, struct.pack('<dd', roll, 0.0))
        vm.write(ra + 0x118, struct.pack('<dd', 100.0, -4.0))
        vm.write(ra + 0x150, struct.pack('<4i', 1, 2, 3, 4))
        for w in range(4):
            vm.write(ra + 0x170 + w * 64, struct.pack('<16i', prev_mat, 0, 2, 0, 0, 3, 0, 10, 3, 0, 0, 0, 10, 0, 99, 8))
        vm.write(ra + 0x2fc, struct.pack('<4d', 4.0, 4.0, -4.0, -4.0))
        vm.write(ra + 0x31c, struct.pack('<4d', 5.0, -5.0, 5.0, -5.0))
        vm.write(ra + 0x364, struct.pack('<i', prev_sec))
        vm.write(ra + 0x36c, struct.pack('<i', 99))
        vm.write(ra + 0x370, struct.pack('<i', prev_sec))
        vm.write(ra + 0x374, struct.pack('<ii', lap, stage))
        vm.write(ra + 0x39c, struct.pack('<i', 77))
        vm.write(ra + 0x3a4, struct.pack('<dd', total_time, lap_time))
        vm.write(ra + 0x554, struct.pack('<ii', spin, timer558))
        if timer558:
            vm.write(ra + 0x55c, struct.pack('<ii', 1, 0))
        vm.write(ra + 0x5cc, struct.pack('<d', 1.5))
        vm.write(ra + 0x608, struct.pack('<i', 5))

        if n_racers > 1:
            other = RACERS + (1 - racer) * RACER_STRIDE
            ox, oz = (15.0, 25.0) if other_near else (500.0, 500.0)
            vm.write(other + 0x00, struct.pack('<3d', ox, y, oz))

        vm.write(pa + 0x00, struct.pack('<ii', model, pkind))
        vm.write(ca + 0x30, struct.pack('<d', 10.0))

        vm.write(4803040, struct.pack('<i', 1))
        vm.write(0x563d20, struct.pack('<i', 0))
        vm.write(5582788, struct.pack('<i', track_idx))
        vm.write(0x55306c, struct.pack('<i', split))
        vm.write(6394608, struct.pack('<i', n_racers))
        vm.write(0x54f980, struct.pack('<d', 55.0))
        vm.write(0x5287f8, struct.pack('<i', track_cnt))
        vm.write(0x527f6c, struct.pack('<i', mode))
        vm.write(6525856 + 1427, struct.pack('<i', lang))
        vm.write(6525856 + track_idx * 120 + 467, struct.pack('<d', best_track))
        vm.write(5568944, struct.pack('<d', best_lap))
        vm.write(5568972, struct.pack('<I', PLC_BUF))
        vm.write(5568776, struct.pack('<I', POS_DESCS))
        vm.write(5398124, struct.pack('<I', SOURCES))
        vm.write(5582712, struct.pack('<i', src_cnt))
        vm.write(5582608, struct.pack('<3i', net, 0, 0))
        vm.write(0x552ffc, struct.pack('<I', PLAYERS))
        vm.write(0x5daffc, struct.pack('<I', RACERS))
        vm.write(0x5db02c, struct.pack('<I', CARS_DESC))
        vm.write(0x563da4, struct.pack('<I', WHEEL_GEOM))
        vm.write(0x563d54, struct.pack('<I', CAMERAS))
        vm.write(6394624, struct.pack('<i', cooldown))
        vm.write(0x553090, struct.pack('<d', 123.5))
        vm.write(0x563ce8, struct.pack('<i', style))
        vm.write(0x527f40, struct.pack('<2I', 9, 9))
        vm.write(0x5285d0, struct.pack('<I', 0))
        vm.write(0x553280, struct.pack('<i', 0))
        vm.write(0x4949a8, struct.pack('<i', 0))

        # Stub Random_GetUnitFloat with real x87 fld qword [PARTICLE_SCRATCH+0x1f8]; ret
        vm.write(PARTICLE_SCRATCH + 0x1f8, struct.pack('<d', rand))
        vm.write(0x446180, b'\xdd\x05' + struct.pack('<I', PARTICLE_SCRATCH + 0x1f8) + b'\xc3')

        hook_ret(0x412fc0, do_ray)
        hook_ret(0x4269a0, do_transform)
        hook_ret(0x427dc0, do_special)
        hook_ret(0x428730, do_ground)
        hook_ret(0x434380, do_particle)
        hook_ret(0x43e710, do_sound)
        hook_ret(0x441170, do_notify)
        hook_ret(0x447070, do_set_mesh)
        hook_ret(0x45b5c0, do_log)
        hook_ret(0x4697e0, do_exit)

        sp = STACK
        vm.write(sp, words(STOP, racer))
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

        rb = bytes(uc.mem_read(ra, 0x60c))
        cb = bytes(uc.mem_read(ca, 0xd4))
        ev_4844 = struct.unpack('<i', bytes(uc.mem_read(ra + 0x4844, 4)))[0]
        return dict(
            final=dict(
                cooldown=struct.unpack('<i', bytes(uc.mem_read(6394624, 4)))[0],
                shake_active=struct.unpack('<i', bytes(uc.mem_read(4803040, 4)))[0],
                best_lap=round(struct.unpack('<d', bytes(uc.mem_read(5568944, 8)))[0], 6),
                speed=round(struct.unpack_from('<d', rb, 0x20)[0], 6),
                roll=round(struct.unpack_from('<d', rb, 0x108)[0], 6),
                pitch=round(struct.unpack_from('<d', rb, 0x110)[0], 6),
                height=round(struct.unpack_from('<d', rb, 0x120)[0], 6),
                prev_height=round(struct.unpack_from('<d', rb, 0x128)[0], 6),
                avg_grip=round(struct.unpack_from('<d', rb, 0x148)[0], 8),
                mats=list(struct.unpack_from('<4i', rb, 0x150)),
                prev_mats=list(struct.unpack_from('<4i', rb, 0x160)),
                air=struct.unpack_from('<i', rb, 0x270)[0],
                elev=struct.unpack_from('<i', rb, 0x274)[0],
                flags=list(struct.unpack_from('<3i', rb, 0x354)),
                track=list(struct.unpack_from('<5i', rb, 0x364)),
                laps=struct.unpack_from('<i', rb, 0x374)[0],
                stage=struct.unpack_from('<i', rb, 0x378)[0],
                spin=struct.unpack_from('<i', rb, 0x554)[0],
                mesh_state=list(struct.unpack_from('<3i', rb, 0x558)),
                wall=struct.unpack_from('<i', rb, 0x57c)[0],
                fallback_flag=list(struct.unpack_from('<2i', rb, 0x5fc)),
                sec_timer=struct.unpack_from('<i', rb, 0x608)[0],
                net_evt=ev_4844,
                cam_speed=round(struct.unpack_from('<d', cb, 0x30)[0], 6),
                cam_grips=[round(struct.unpack_from('<d', cb, 0xc4)[0], 8),
                           round(struct.unpack_from('<d', cb, 0xcc)[0], 8)],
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
    oracle = PhysicsTickOracle()
    owner = 'decomp/src/race_physics_tick.c'
    run_contract_v2(
        'race-physics-tick-v1', owner, owner, '_Race_UpdateVehiclePhysics',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    if (g_physicsTransformSoundCooldown > 0) {\n        g_physicsTransformSoundCooldown -= 1;\n    }',
            'g_physicsTransformSoundCooldown -= 1;',
            'g_physicsTransformSoundCooldown += 0;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
