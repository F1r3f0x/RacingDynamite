"""Differential contract for Race_ResolveVehicleContacts (race_vehicle_contacts.c)."""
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

ENTRY = 0x426b40
EXTENT = 4645
BODY_HASH = '5461b57d37fe8ae31cc33da4f7dd32d3208085f21d12030a2a94fc5470dc93dd'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x769200
CAMERAS = 0x769400
CARS_DESC = 0x769800
MESH_SRC = 0x76a000
WHEEL_SRC = 0x76a800
WHEEL_GEOM = 0x76b000
PKT_BUF = 0x76b400
SPECIAL_BUF = 0x76b600
MESH_SCRATCH = 0x76c000
WHEEL_SCRATCH = 0x770000
PARTICLE_SCRATCH = 0x774000
SMOKE_FRAMES = 0x774200
END = 0x775000

RACER_STRIDE = 0x484c
PLAYER_STRIDE = 0x4c
CAM_STRIDE = 0x1d0
MESH_SCRATCH_STRIDE = 8000

DATA = {
    '_g_CinematicCameraAngleState': 0x563d20,
    '_g_IsSplitScreen': 0x55306c,
    '_g_RaceTimer': 0x54f980,
    '_g_TrackSplineCount': 0x5287f8,
    '_g_gameMode527F6C': 0x527f6c,
    '_g_ghostCarModels5DB000': 0x5db000,
    '_g_ghostWheelModels552E60': 0x552e60,
    '_g_ghostWheelOffsetX5533B0': 0x5533b0,
    '_g_ghostWheelOffsetZ553300': 0x553300,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pRaceCarDescriptors5DB02C': 0x5db02c,
    '_g_pRaceWheelModelGeometry563DA4': 0x563da4,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_physicsTransformSoundCooldown': 0x619300,
    '_g_raceChangedCarMeshScratch': 0x603ae0,
    '_g_raceParticleScratch': 0x639330,
    '_g_raceTime553090': 0x553090,
    '_g_raceTrackStyle563CE8': 0x563ce8,
    '_g_resetShake527F40': 0x527f40,
    '_g_resetWord5285D0': 0x5285d0,
    '_g_variable553280': 0x553280,
    '_g_leaderDebounceTimer4949A8': 0x4949a8,
    '_g_physicsModelGrip': 0x492358,
    '_g_physicsGroundGrip': 0x4972d0,
    '_g_physicsAiGrip': 0x499930,
    '_g_raceAiModelRankIndex': 0x499a90,
    '_g_raceSmokeFrames': 0x497ff8,
    '_g_raceGhostStyleScores': 0x492a08,
    '_g_raceRoadResetMeshError': 0x499248,
    '_g_raceWheelGeometryScratch': 0x5537d0,
    '_g_contactsRayHeight': 0x479d80,
    '_g_contactsQuarter': 0x479d90,
    '_g_contactsFixedScale': 0x479d98,
    '_g_contactsParticleRange': 0x479da0,
    '_g_contactsParticleBias': 0x479da8,
    '_g_contactsThree': 0x479db0,
    '_g_contactsParticleSpinRange': 0x479db8,
    '_g_contactsMeshScaleX': 0x479dc0,
    '_g_contactsMeshScaleY': 0x479dc8,
    '_g_contactsMeshScaleZ': 0x479dd0,
    '_g_contactsSmokePeriod': 0x479dd8,
    '_g_contactsSmokePositionBias': 0x479de0,
    '_g_contactsSmokeHeight': 0x479de8,
    '_g_contactsHalf': 0x479df0,
    '_g_contactsOne': 0x479df8,
    '_g_contactsSmokeRotation': 0x479e00,
}

CALLS = {
    '_Menu_RaycastSpatialGrid': 0x412fc0,
    '_Race_QueryGroundSurface': 0x427dc0,
    '_Race_PublishSceneryParticle': 0x434380,
    '_Random_GetUnitFloat': 0x446180,
    '_Race_PlaySpatialSound': 0x43e710,
    '_Lisa_SetDynamicObjectMesh': 0x447070,
    '_Log_Printf': 0x45b5c0,
    '__ftol': FTOL,
}

CASES = [
    ('normal-contact-and-player-grip', dict(racer=0, evt=0, mat=2, sec=10, style=1, pkind=0, model=2, stage=0, lap=0)),
    ('ai-grip-and-quarter-stage-1', dict(racer=1, evt=0, mat=4, sec=12, style=2, pkind=1, model=3, stage=0, lap=0, track_cnt=40)),
    ('quarter-stage-2-and-3', dict(racer=0, evt=0, mat=1, sec=35, style=0, pkind=0, model=0, stage=2, lap=1, track_cnt=40)),
    ('lap-advance-and-finish-split', dict(racer=1, evt=0, mat=3, sec=0, prev_sec=-39, style=0, pkind=0, model=0, stage=3, lap=2, track_cnt=40, split=1, mode=0)),
    ('special-query-triggers-event-1', dict(racer=0, evt=0, mat=5, sec=5, special_en=1, special_hit=0x12d, rand=0.25)),
    ('event-minus-1-particle', dict(racer=0, evt=-1, mat=2, sec=5)),
    ('event-minus-2-and-minus-3', dict(racer=0, evt=-2, mat=2, sec=5)),
    ('event-minus-3-particle', dict(racer=0, evt=-3, mat=2, sec=5)),
    ('event-2-sound-cooldown-zero', dict(racer=0, evt=2, mat=2, sec=5, cooldown=0, y=10.0)),
    ('event-3-mesh-scale-and-smoke', dict(racer=0, evt=3, mat=2, sec=5, rand=0.0, mesh_err=1)),
    ('mesh-restore-at-limit-200', dict(racer=0, evt=0, mat=2, sec=5, timer558=199, rand=0.5, mesh_err=0)),
    ('tracking-guard-mismatch-and-invalid-mat', dict(racer=0, evt=0, mat=-1, sec=5, sec1=9, prev_sec=3)),
]


class ContactsOracle:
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

    def observe(self, vm, original, racer=0, evt=0, mat=2, sec=5, sec1=None, prev_sec=5,
                style=0, pkind=0, model=0, stage=0, lap=0, track_cnt=40, split=0, mode=0,
                special_en=0, special_hit=0, cooldown=5, y=10.0, timer558=0, rand=0.25,
                mesh_err=0):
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
            s_val = sec if (idx != 1 or sec1 is None) else sec1
            pkt = struct.pack('<16i',
                              mat, 0, 2, 0,
                              0, 4 + idx * 2, 0,
                              10, 4 + idx * 2, 0,
                              0, 0, 10,
                              0, s_val, 7 + idx)
            uc_.mem_write(PKT_BUF, pkt)
            events.append(('ray', x, ry, z, s_val))
            return PKT_BUF

        def do_special(uc_, sp_):
            args = struct.unpack('<5i', bytes(uc_.mem_read(sp_ + 4, 20)))
            events.append(('special', *args))
            uc_.mem_write(SPECIAL_BUF, struct.pack('<i', special_hit))
            return SPECIAL_BUF

        def do_particle(uc_, sp_):
            ptr = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            words_p = struct.unpack('<23i', bytes(uc_.mem_read(ptr, 23 * 4)))
            events.append(('particle', *words_p[:15], words_p[16], words_p[19], words_p[22]))
            return 0

        def do_rand(uc_, sp_):
            # Return float in ST0 via x87 fld double (actually hook_ret overwrites EIP, so push onto x87 stack directly)
            # Better: emulate Random_GetUnitFloat by putting `rand` via tiny helper or writing a small stub
            events.append(('rand',))
            return None

        def do_sound(uc_, sp_):
            args = struct.unpack('<7i2f', bytes(uc_.mem_read(sp_ + 4, 36)))
            events.append(('sound', *args[:7], round(args[7], 2), round(args[8], 2)))
            return 0

        def do_set_mesh(uc_, sp_):
            args = struct.unpack('<7I', bytes(uc_.mem_read(sp_ + 4, 28)))
            events.append(('set_mesh', args[0] - CARS_DESC, args[1], args[2], args[3], args[4], args[5], args[6]))
            return mesh_err

        def do_log(uc_, sp_):
            ptr = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            events.append(('log', ptr))
            return 0

        vm.write(HEAP, b'\x00' * (END - HEAP))

        # Populate car mesh: 2 verts, 1 poly (2 + 6 + 11 = 19 ints)
        mesh_data = [2, 1, 10, 20, 30, -10, 5, -20] + [i + 1 for i in range(11)]
        vm.write(MESH_SRC, struct.pack('<' + 'i' * len(mesh_data), *mesh_data))
        # Populate wheel mesh header + 2 verts
        vm.write(WHEEL_SRC, struct.pack('<8i', 2, 0, 1, 2, 3, 4, 5, 6))
        for w in range(4):
            vm.write(WHEEL_GEOM + (model * 4 + w) * 0x10, struct.pack('<4i', 2, 0, 0, 0))
            vm.write(0x552e60 + (model * 4 + w) * 4, struct.pack('<I', WHEEL_SRC))
            vm.write(0x5533b0 + (model * 4 + w) * 4, struct.pack('<i', 100 + w))
            vm.write(0x553300 + (model * 4 + w) * 4, struct.pack('<i', 200 + w))
        vm.write(0x5db000 + model * 4, struct.pack('<I', MESH_SRC))

        ra = RACERS + racer * RACER_STRIDE
        pa = PLAYERS + racer * PLAYER_STRIDE
        ca = CAMERAS + racer * CAM_STRIDE
        vm.write(ra + 0x00, struct.pack('<3d', 10.0, y, 20.0))
        vm.write(ra + 0x48, struct.pack('<dd', 12.0, 22.0))
        vm.write(ra + 0xf8, struct.pack('<d', 0.25))
        vm.write(ra + 0x120, struct.pack('<d', -4.0))
        vm.write(ra + 0x150, struct.pack('<4i', 1, 2, 3, 4))
        vm.write(ra + 0x2fc, struct.pack('<4d', 1.0, -1.0, 1.0, -1.0))
        vm.write(ra + 0x31c, struct.pack('<4d', 2.0, 2.0, -2.0, -2.0))
        vm.write(ra + 0x364, struct.pack('<i', prev_sec))
        vm.write(ra + 0x36c, struct.pack('<i', 99))
        vm.write(ra + 0x370, struct.pack('<i', prev_sec))
        vm.write(ra + 0x374, struct.pack('<ii', lap, stage))
        vm.write(ra + 0x39c, struct.pack('<i', 77))
        vm.write(ra + 0x3ac, struct.pack('<ii', 111, 222))
        vm.write(ra + 0x558, struct.pack('<i', timer558))
        if timer558:
            vm.write(ra + 0x55c, struct.pack('<ii', 1, 0))
        vm.write(ra + 0x5cc, struct.pack('<d', 1.5))
        vm.write(ra + 0x608, struct.pack('<i', 5))

        vm.write(pa + 0x00, struct.pack('<ii', model, pkind))
        vm.write(ca + 0xc4, struct.pack('<dd', 0.0, 0.0))

        vm.write(0x563d20, struct.pack('<i', 0))
        vm.write(0x55306c, struct.pack('<i', split))
        vm.write(0x54f980, struct.pack('<d', 55.0))
        vm.write(0x5287f8, struct.pack('<i', track_cnt))
        vm.write(0x527f6c, struct.pack('<i', mode))
        vm.write(0x552ffc, struct.pack('<I', PLAYERS))
        vm.write(0x5daffc, struct.pack('<I', RACERS))
        vm.write(0x5db02c, struct.pack('<I', CARS_DESC))
        vm.write(0x563da4, struct.pack('<I', WHEEL_GEOM))
        vm.write(0x563d54, struct.pack('<I', CAMERAS))
        vm.write(0x619300, struct.pack('<i', cooldown))
        vm.write(0x553090, struct.pack('<d', 123.5))
        vm.write(0x563ce8, struct.pack('<i', style))
        vm.write(0x527f40, struct.pack('<2I', 9, 9))
        vm.write(0x5285d0, struct.pack('<I', special_en))
        vm.write(0x553280, struct.pack('<i', 0))
        vm.write(0x4949a8, struct.pack('<i', 0))

        # Stub Random_GetUnitFloat with real x87 fld qword [PARTICLE_SCRATCH+0x1f8]; ret
        vm.write(PARTICLE_SCRATCH + 0x1f8, struct.pack('<d', rand))
        vm.write(0x446180, b'\xdd\x05' + struct.pack('<I', PARTICLE_SCRATCH + 0x1f8) + b'\xc3')

        hook_ret(0x412fc0, do_ray)
        hook_ret(0x427dc0, do_special)
        hook_ret(0x434380, do_particle)
        hook_ret(0x43e710, do_sound)
        hook_ret(0x447070, do_set_mesh)
        hook_ret(0x45b5c0, do_log)

        sp = STACK
        vm.write(sp, words(STOP, racer, evt))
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
        scaled_mesh = list(struct.unpack('<19i', bytes(uc.mem_read(0x603ae0 + racer * MESH_SCRATCH_STRIDE, 19 * 4))))
        restored_w = list(struct.unpack('<6i', bytes(uc.mem_read(0x5537d0 + racer * 0x2080 + 8, 6 * 4))))
        return dict(
            final=dict(
                cooldown=struct.unpack('<i', bytes(uc.mem_read(0x619300, 4)))[0],
                finish_cnt=struct.unpack('<i', bytes(uc.mem_read(0x553280, 4)))[0],
                race_timer=round(struct.unpack('<d', bytes(uc.mem_read(0x54f980, 8)))[0], 6),
                cam_angle=struct.unpack('<i', bytes(uc.mem_read(0x563d20, 4)))[0],
                debounce=struct.unpack('<i', bytes(uc.mem_read(0x4949a8, 4)))[0],
                shake=list(struct.unpack('<2I', bytes(uc.mem_read(0x527f40, 8)))),
                mats=list(struct.unpack_from('<4i', rb, 0x150)),
                prev_mats=list(struct.unpack_from('<4i', rb, 0x160)),
                avg_grip=round(struct.unpack_from('<d', rb, 0x148)[0], 8),
                height=round(struct.unpack_from('<d', rb, 0x120)[0], 6),
                prev_height=round(struct.unpack_from('<d', rb, 0x128)[0], 6),
                track=list(struct.unpack_from('<5i', rb, 0x364)),
                stage=struct.unpack_from('<i', rb, 0x378)[0],
                laps=struct.unpack_from('<i', rb, 0x374)[0],
                flags=list(struct.unpack_from('<3i', rb, 0x354)),
                mesh_state=list(struct.unpack_from('<3i', rb, 0x558)),
                sec_timer=struct.unpack_from('<i', rb, 0x608)[0],
                cam_grips=[round(struct.unpack_from('<d', cb, 0xc4)[0], 8),
                           round(struct.unpack_from('<d', cb, 0xcc)[0], 8)],
                scaled_mesh=scaled_mesh[:8],
                restored_w=restored_w,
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
    oracle = ContactsOracle()
    owner = 'decomp/src/race_vehicle_contacts.c'
    run_contract_v2(
        'race-vehicle-contacts-v1', owner, owner, '_Race_ResolveVehicleContacts',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '            g_physicsTransformSoundCooldown = 0x0f;',
            '= 0x0f;',
            '= 0x01;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
