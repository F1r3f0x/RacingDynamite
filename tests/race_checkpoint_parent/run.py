"""Differential contract for Race_UpdateCheckpointCollisions (race.c checkpoint/obstacle collision & flight)."""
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

ENTRY = 0x429a40
EXTENT = 3718
BODY_HASH = '4f771d8f3ee828e2dc2b6db70c9a755179b08fb1e0dd7d9fede27d0ec8eccd90'

HEAP = 0x760000
CPS = 0x760000
RACERS = 0x760400
CAMS = 0x765000
DESCS = 0x765400
GROUND = 0x765600
END = 0x766000

DATA = {
    '_g_raceCheckpointCount54F954': 0x54f954,
    '_g_raceCheckpointRecords': 0x54f904,
    '_g_NumRacers': 0x6192f0,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_posAnimatedDescriptors': 0x54f908,
    '_g_raceCheckpointCarPolygon': 0x4cd848,
    '_g_raceCheckpointObjectPolygon': 0x4cd868,
    '_g_raceCheckpointMoveError': 0x499344,
    '_g_raceCheckpointTextureRects': 0x497ef8,
    '_g_raceParticleScratch': 0x639330,
    '_g_raceCheckpointHeightSeparation': 0x479e70,
    '_g_raceCheckpointHorizontalSeparation': 0x479e78,
    '_g_raceCheckpointPolygonHalfWidth': 0x479e80,
    '_g_raceCheckpointTwo': 0x479e88,
    '_g_raceCheckpointInitialSpinScale': 0x479e90,
    '_g_raceCheckpointSoundImpactThreshold': 0x479e98,
    '_g_raceCheckpointSoundVolumeScale': 0x479ea0,
    '_g_raceCheckpointHorizontalDrag': 0x479ea8,
    '_g_raceCheckpointGravity': 0x479eb0,
    '_g_raceCheckpointAngleTurn': 0x479ec0,
    '_g_raceCheckpointAngleUpperBound': 0x479ec8,
    '_g_raceCheckpointAngularDrag': 0x479ed0,
    '_g_raceCheckpointHorizontalLimit': 0x479ed8,
    '_g_raceCheckpointLowerHeight': 0x479ee0,
    '_g_raceCheckpointUpperHeight': 0x479ee8,
    '_g_raceCheckpointGroundClearance': 0x479ef0,
    '_g_raceCheckpointHorizontalBounce': 0x479ef8,
    '_g_raceCheckpointVerticalBounce': 0x479f00,
    '_g_raceCheckpointMaximumRise': 0x479f08,
    '_g_raceCheckpointBounceSpinScale': 0x479f10,
    '_g_raceCheckpointParticlePositionScale': 0x479f18,
    '_g_raceCheckpointAnimationIncrement': 0x479f20,
}

CALLS = {
    '_Race_FindPolygonEdgeContacts': 0x4295e0,
    '_Race_SolveCollisionImpulse': 0x4292c0,
    '_Random_GetUnitFloat': 0x446180,
    '_Race_PlaySpatialSound': 0x43e710,
    '_Menu_RaycastSpatialGrid': 0x412fc0,
    '_Race_ReflectVelocityOnNormal': 0x42a8d0,
    '_Lisa_UpdateObjectSpatialGrid': 0x446f30,
    '_Log_Printf': 0x45b5c0,
    '_Race_PublishSceneryParticle': 0x434380,
    '__ftol': FTOL,
}

CASES = [
    ('count-zero', dict(count=0)),
    ('inactive-miss-far', dict(count=1, racers=1, rx=500.0, ry=10.0, rz=500.0, cx=100.0, cy=10.0, cz=100.0)),
    ('inactive-hit-low-impact', dict(count=1, racers=1, poly_hit=1, imp_hit=1, r_imp=5.0, obs_imp=2.0)),
    ('inactive-hit-high-impact-sound', dict(count=1, racers=1, poly_hit=1, imp_hit=1, r_imp=15.0, obs_imp=3.0)),
    ('flight-bounce-and-wrap', dict(count=1, active=1, cx=100.0, cy=10.0, cz=200.0, cvx=10.0, cvy=-5.0, cvz=4.0, ax=-5.0, ay=3605.0, az=-2.0, svx=1.0, svy=2.0, svz=3.0, ground_hit=1)),
    ('flight-settle-slow', dict(count=1, active=1, cx=100.0, cy=10.0, cz=200.0, cvx=0.5, cvy=0.2, cvz=0.5, ground_hit=1)),
    ('flight-clamp-and-move-error', dict(count=1, active=1, cx=60000.0, cy=-12000.0, cz=-100.0, ground_hit=0, move_rc=1)),
    ('kind4-anim-frame0', dict(count=1, kind=4, anim_frame=0.0, anim_limit=20)),
    ('kind4-anim-frame3-and-wrap', dict(count=1, kind=4, anim_frame=3.0, anim_limit=20)),
    ('kind4-anim-wrap', dict(count=1, kind=4, anim_frame=19.5, anim_limit=20)),
]


class CheckpointParentOracle:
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

    def observe(self, vm, original, count=1, racers=0, kind=1, active=0,
                rx=100.0, ry=10.0, rz=100.0, cx=100.0, cy=10.0, cz=100.0,
                cvx=0.0, cvy=0.0, cvz=0.0, ax=0.0, ay=0.0, az=0.0,
                svx=0.0, svy=0.0, svz=0.0, poly_hit=0, imp_hit=0, r_imp=0.0, obs_imp=0.0,
                ground_hit=0, move_rc=0, anim_frame=0.0, anim_limit=20):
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

        def do_poly(uc_, sp_):
            events.append(('poly',))
            return poly_hit

        def do_imp(uc_, sp_):
            r_ptr, o_ptr = struct.unpack('<II', bytes(uc_.mem_read(sp_ + 4, 8)))
            events.append(('imp',))
            if imp_hit:
                uc_.mem_write(r_ptr + 48, struct.pack('<f', r_imp))
                uc_.mem_write(o_ptr + 48, struct.pack('<f', obs_imp))
                uc_.mem_write(o_ptr + 16, struct.pack('<dd', 6.0, 7.0))
            return imp_hit

        def do_rand(uc_, sp_):
            events.append(('rand',))
            # Return 0.5 on x87 ST0 via a tiny fld constant? Simpler: patch ST0 by running fld1!
            # Use a tiny scratch double at GROUND+128 and just skip modifying ST0? Wait:
            # Instead, leave Random_GetUnitFloat unhooked? No, let's inject a float via FPU hook or real rand.
            return 0

        def do_sound(uc_, sp_):
            args = struct.unpack('<7i2f', bytes(uc_.mem_read(sp_ + 4, 36)))
            events.append(('sound', args[4], args[5], round(args[7], 3), round(args[8], 3)))
            return 0

        def do_ray(uc_, sp_):
            x, y, z = struct.unpack('<iii', bytes(uc_.mem_read(sp_ + 4, 12)))
            events.append(('ray', x, y, z))
            if ground_hit:
                # Plane y = -50 -> ground_y = -(-50) + 15 = 65 > cy=10!
                uc_.mem_write(GROUND, struct.pack('<13i', 1, 0, 100, 0, 100, -50, 200, 150, -50, 200, 100, -50, 250))
            else:
                uc_.mem_write(GROUND, struct.pack('<13i', -1, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0))
            return GROUND

        def do_refl(uc_, sp_):
            p = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            vals = struct.unpack('<6d', bytes(uc_.mem_read(p, 48)))
            events.append(('refl', [round(v, 4) for v in vals]))
            uc_.mem_write(p + 24, struct.pack('<3d', 8.0, 12.0, -3.0))
            return None

        def do_move(uc_, sp_):
            d = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            pose = struct.unpack('<6i', bytes(uc_.mem_read(d + 4, 24)))
            events.append(('move', list(pose)))
            return move_rc

        def do_log(uc_, sp_):
            ptr = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            events.append(('log', ptr == 0x499344))
            return 0

        def do_spawn(uc_, sp_):
            s = bytes(uc_.mem_read(0x639330, 0x5c))
            type_, px, py, pz = struct.unpack_from('<4i', s, 0)
            rot_z = struct.unpack_from('<i', s, 0x38)[0]
            f58 = struct.unpack_from('<i', s, 0x58)[0]
            events.append(('spawn', type_, px, py, pz, rot_z - 0x497ef8, f58))
            return None

        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x639330, b'\x00' * 0x60)

        # Checkpoint 0
        cp = bytearray(0x98)
        struct.pack_into('<iii', cp, 0x00, kind, 0, active)
        struct.pack_into('<3d', cp, 0x0c, cx, cy, cz)
        struct.pack_into('<3d', cp, 0x24, cvx, cvy, cvz)
        struct.pack_into('<3d', cp, 0x3c, ax, ay, az)
        struct.pack_into('<3d', cp, 0x54, svx, svy, svz)
        struct.pack_into('<fi', cp, 0x90, anim_frame, anim_limit)
        vm.write(CPS, bytes(cp))

        # Racer 0
        vm.write(RACERS + 0x00, struct.pack('<3d', rx, ry, rz))
        vm.write(RACERS + 0x2fc, struct.pack('<4d', -2.0, 2.0, 2.0, -2.0))
        vm.write(RACERS + 0x31c, struct.pack('<4d', -1.0, -1.0, 1.0, 1.0))
        vm.write(RACERS + 0x634, struct.pack('<3f', 100.0, 50.0, 0.0))

        # Globals
        vm.write(0x54f954, struct.pack('<i', count))
        vm.write(0x54f904, struct.pack('<I', CPS))
        vm.write(0x6192f0, struct.pack('<i', racers))
        vm.write(0x5daffc, struct.pack('<I', RACERS))
        vm.write(0x563d54, struct.pack('<I', CAMS))
        vm.write(0x54f908, struct.pack('<I', DESCS))

        # Deterministic PRNG seed for real Random_GetUnitFloat
        vm.write(0x4bc534, struct.pack('<I', 12345))

        hook_ret(0x4295e0, do_poly)
        hook_ret(0x4292c0, do_imp)
        hook_ret(0x43e710, do_sound)
        hook_ret(0x412fc0, do_ray)
        hook_ret(0x42a8d0, do_refl)
        hook_ret(0x446f30, do_move)
        hook_ret(0x45b5c0, do_log)
        hook_ret(0x434380, do_spawn)

        sp = STACK
        vm.write(sp, words(STOP))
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

        out = bytes(uc.mem_read(CPS, 0x98))
        act = struct.unpack_from('<i', out, 0x08)[0]
        pos = [round(v, 6) for v in struct.unpack_from('<3d', out, 0x0c)]
        vel = [round(v, 6) for v in struct.unpack_from('<3d', out, 0x24)]
        ang = [round(v, 6) for v in struct.unpack_from('<3d', out, 0x3c)]
        spin = [round(v, 6) for v in struct.unpack_from('<3d', out, 0x54)]
        af = round(struct.unpack_from('<f', out, 0x90)[0], 6)
        return dict(final=dict(act=act, pos=pos, vel=vel, ang=ang, spin=spin, af=af), accesses=events)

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
    oracle = CheckpointParentOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-checkpoint-parent-v1', owner, owner, '_Race_UpdateCheckpointCollisions',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '*(float *)(cp + 0x90) += g_raceCheckpointAnimationIncrement;',
            '+= g_raceCheckpointAnimationIncrement;',
            '-= g_raceCheckpointAnimationIncrement;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
