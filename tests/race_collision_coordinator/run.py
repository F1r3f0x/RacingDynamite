"""Differential contract for Race_StepPhysicsFrame (race_collision_coordinator.c)."""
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

ENTRY = 0x422680
EXTENT = 3989
BODY_HASH = '8f6a120bb1889e5b124359e01c423522cd7223983c721a90e55a946355b7418d'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x769200
CONFIGS = 0x769400
CAMERAS = 0x769700
LISA_CAM = 0x769c00
ROAD = 0x769e00
SEG = 0x76a000
END = 0x76b000

RACER_STRIDE = 0x484c
PLAYER_STRIDE = 0x4c
CONFIG_STRIDE = 0xc8
CAM_STRIDE = 0x1d0

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_NumRacers': 0x6192f0,
    '_g_RaceTimer': 0x54f980,
    '_g_RaceTimer_P2': 0x552e48,
    '_g_TrackSegmentTable': 0x552e40,
    '_g_gameMode': 0x527f6c,
    '_g_lisaCamera': 0x63c5f0,
    '_g_lisaVisibilityRegion': 0x63c5d8,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_pVehicleConfigs': 0x5daff4,
    '_g_raceNetworkState': 0x552f10,
    '_g_physicsStepToggle': 0x5531b8,
    '_g_physicsStepRacerCursor': 0x563d44,
    '_g_physicsStepAccumulator': 0x54f948,
    '_g_ghostDisabledFlag': 0x5530b8,
    '_g_coordinatorStep': 0x479a50,
    '_g_coordinatorSpeedScale': 0x479a58,
    '_g_coordinatorScaleBase': 0x479a60,
    '_g_coordinatorContactVolumeScale': 0x479a68,
    '_g_coordinatorContactVolumeBase': 0x479a70,
    '_g_coordinatorLowGripThreshold': 0x479a78,
    '_g_coordinatorAirborneMargin': 0x479a88,
    '_g_coordinatorPairRange': 0x479a90,
    '_g_coordinatorPairHeight': 0x479a98,
    '_g_coordinatorTransformRange': 0x479aa0,
    '_g_coordinatorImpactThreshold': 0x479aa8,
    '_g_coordinatorPairVolumeScale': 0x479ab0,
    '_g_coordinatorVisibilityTimerLimit': 0x479ab8,
    '_g_coordinatorCameraHeight': 0x479ac0,
    '_g_coordinatorClearanceCacheDistance': 0x479ad8,
    '_g_coordinatorSceneryImpactThreshold': 0x479ae0,
    '_g_coordinatorSceneryVolumeScale': 0x479ae8,
    '_g_coordinatorPositionScale': 0x479af0,
    '_g_coordinatorSpeedDisplayScale': 0x479af8,
    '_g_coordinatorAiTimerLimit': 0x479b08,
    '_g_coordinatorGhostTimerSentinel': 0x479b10,
}

CALLS = {
    '_Race_IntegrateVehicleDynamics': 0x40e6b0,
    '_Race_FindVehiclePairContacts': 0x40f050,
    '_Race_FindSegmentQuadContacts': 0x40f960,
    '_Race_TransformFourPoints': 0x40fee0,
    '_Race_UpdateAiController': 0x4134e0,
    '_Race_UpdateElimination': 0x423620,
    '_Race_IntegrateVerticalBody': 0x423aa0,
    '_Race_HandleVehicleLanding': 0x423ea0,
    '_Race_UpdateCameraTracking': 0x423f00,
    '_Race_ClampBodyAcceleration': 0x423f70,
    '_Race_CaptureImpactParticles': 0x4242b0,
    '_Race_UpdateVehiclePhysics': 0x424570,
    '_Race_ResetVehicleMesh': 0x4269a0,
    '_Race_ResolveVehicleContacts': 0x426b40,
    '_Race_CollectClearanceEdges': 0x428b90,
    '_Race_PlaySpatialSound': 0x43e710,
    '_Race_RecalculateStandings': 0x440c90,
    '_Race_ApplyVehicleControlSink': 0x442030,
    '_Race_SelectAutomaticGear': 0x444e20,
    '_Race_CaptureGhostFrame': 0x445c10,
    '_Math_NormalizeAngleRadians': 0x446330,
    '_Math_WrapRange': 0x446390,
    '_Lisa_CollectOrthographicVisibleObjects': 0x448c30,
    '__ftol': FTOL,
}

CASES = [
    ('early-exit-below-half', dict(accum=0.1, elapsed=0.2, n=2)),
    ('early-exit-exact-half', dict(accum=0.0, elapsed=0.5, n=1)),
    ('single-local-racer-step', dict(accum=0.2, elapsed=0.5, n=1, grip=0.8, contact_timer=1, net=2, parity=1, gear_auto=1, timer_p2=200.0)),
    ('single-local-low-grip-ai-sink', dict(accum=0.2, elapsed=0.5, n=1, grip=0.2, contact_timer=4, net=3, parity=1, selected=1, timer_p2=50.0)),
    ('two-racers-pair-wreck-and-impact', dict(accum=0.0, elapsed=0.6, n=2, r1_x=10.0, r1_z=10.0, r1_vy=1.0, r2_x=20.0, r2_z=15.0, r2_vy=5.0, pair_hit=1, pair_imp=20.0, mode=3)),
    ('scenery-contact-cache-miss', dict(accum=0.0, elapsed=0.6, n=1, scenery=1, spline=-1, timer=10.0, sc_imp=12.0)),
    ('scenery-contact-cache-hit-and-late', dict(accum=0.0, elapsed=0.6, n=1, scenery=1, spline=0, timer=150.0, sc_imp=2.0, cache_hit=1)),
    ('remote-player-and-ghost-capture', dict(accum=0.0, elapsed=0.6, n=2, p1_kind=2, mode=2, timer_p2=10.0)),
    ('ghost-capture-at-sentinel', dict(accum=0.0, elapsed=0.6, n=1, mode=2, timer_p2=-1.0)),
    ('two-step-accumulator-loop', dict(accum=0.4, elapsed=1.0, n=1, net=2, parity=0, selected=0, timer_p2=-2.0)),
]


class CoordinatorOracle:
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

    def observe(self, vm, original, accum=0.0, elapsed=0.6, n=1, grip=0.8, contact_timer=0,
                net=2, parity=0, selected=0, gear_auto=0, timer=10.0, timer_p2=10.0, mode=0,
                r1_x=100.0, r1_z=200.0, r1_vy=0.0, r2_x=1000.0, r2_z=1000.0, r2_vy=0.0,
                pair_hit=0, pair_imp=0.0, scenery=0, spline=0, sc_imp=0.0, cache_hit=0, p1_kind=1):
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

        def rec(name, arg_fmt='', rc=0):
            def fn(uc_, sp_):
                if arg_fmt:
                    args = struct.unpack('<' + arg_fmt, bytes(uc_.mem_read(sp_ + 4, struct.calcsize('<' + arg_fmt))))
                    events.append((name, *[round(a, 4) if isinstance(a, float) else a for a in args]))
                else:
                    events.append((name,))
                return rc
            return fn

        def do_pair(uc_, sp_):
            c1, c2 = struct.unpack('<II', bytes(uc_.mem_read(sp_ + 4, 8)))
            events.append(('pair', (c1 - CAMERAS) // CAM_STRIDE, (c2 - CAMERAS) // CAM_STRIDE))
            if pair_hit:
                uc_.mem_write(c1 + 0x1b8, struct.pack('<d', pair_imp))
                uc_.mem_write(c2 + 0x1b8, struct.pack('<d', pair_imp))
            return pair_hit

        def do_scenery(uc_, sp_):
            c, _, cnt = struct.unpack('<III', bytes(uc_.mem_read(sp_ + 4, 12)))
            events.append(('scenery', (c - CAMERAS) // CAM_STRIDE, cnt))
            uc_.mem_write(c + 0x1b8, struct.pack('<d', sc_imp))
            return 1 if sc_imp else 0

        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(ROAD, struct.pack('<12i', 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0))
        vm.write(SEG, struct.pack('<6i', 7, 0, 0, 11, 0, 0))

        for i in range(n):
            ra = RACERS + i * RACER_STRIDE
            pa = PLAYERS + i * PLAYER_STRIDE
            ca = CAMERAS + i * CAM_STRIDE
            cf = CONFIGS + i * CONFIG_STRIDE
            x, z, vy = (r1_x, r1_z, r1_vy) if i == 0 else (r2_x, r2_z, r2_vy)
            vm.write(ra + 0x00, struct.pack('<3d', x, 10.0, z))
            vm.write(ra + 0x18, struct.pack('<3d', 2.0, vy, 1.0))
            vm.write(ra + 0x118, struct.pack('<d', 110.0))
            vm.write(ra + 0x120, struct.pack('<d', -50.0))
            vm.write(ra + 0x148, struct.pack('<d', grip))
            vm.write(ra + 0x278, struct.pack('<i', contact_timer))
            vm.write(ra + 0x27c, struct.pack('<i', 1))
            vm.write(ra + 0x2f8, struct.pack('<i', 2))
            vm.write(ra + 0x364, struct.pack('<i', spline))
            vm.write(ra + 0x57c, struct.pack('<i', scenery))
            vm.write(ra + 0x5ac, struct.pack('<ii', 12, 15))
            if cache_hit:
                vm.write(ra + 0x4830, struct.pack('<i', 5))
                vm.write(ra + 0x4834, struct.pack('<dd', x, z))
            vm.write(pa + 4, struct.pack('<i', 1 if i == 0 else p1_kind))
            vm.write(pa + 0x0c, struct.pack('<i', gear_auto))
            vm.write(ca + 0x68, struct.pack('<dd', 10.0 + i, 20.0 + i))
            vm.write(ca + 0x98, struct.pack('<d', 5.0))
            vm.write(cf + 0x58, struct.pack('<dd', 3.5, 42.9))

        vm.write(0x5285c0, struct.pack('<i', 0))
        vm.write(0x6192f0, struct.pack('<i', n))
        vm.write(0x54f980, struct.pack('<d', timer))
        vm.write(0x552e48, struct.pack('<d', timer_p2))
        vm.write(0x552e40, struct.pack('<I', SEG))
        vm.write(0x527f6c, struct.pack('<i', mode))
        vm.write(0x63c5f0, struct.pack('<I', LISA_CAM))
        vm.write(0x63c5d8, struct.pack('<i', 0))
        vm.write(0x552ffc, struct.pack('<I', PLAYERS))
        vm.write(0x5daffc, struct.pack('<I', RACERS))
        vm.write(0x552f60, struct.pack('<I', ROAD))
        vm.write(0x563d54, struct.pack('<I', CAMERAS))
        vm.write(0x5daff4, struct.pack('<I', CONFIGS))
        vm.write(0x552f10, struct.pack('<3i', net, 0, 0))
        vm.write(0x5531b8, struct.pack('<I', parity))
        vm.write(0x563d44, struct.pack('<I', selected))
        vm.write(0x54f948, struct.pack('<d', accum))
        vm.write(0x5530b8, struct.pack('<i', 0))

        hook_ret(0x40e6b0, rec('integrate', 'IId'))
        hook_ret(0x40f050, do_pair)
        hook_ret(0x40f960, do_scenery)
        hook_ret(0x40fee0, rec('point', 'Id'))
        hook_ret(0x4134e0, rec('ai', 'i'))
        hook_ret(0x423620, rec('elim'))
        hook_ret(0x423aa0, rec('after_int', 'i'))
        hook_ret(0x423ea0, rec('landing', 'i'))
        hook_ret(0x423f00, rec('tracking', 'i'))
        hook_ret(0x423f70, rec('after_net', 'i'))
        hook_ret(0x4242b0, rec('impact_fx', 'ii'))
        hook_ret(0x424570, rec('phys', 'i'))
        hook_ret(0x4269a0, rec('wreck', 'i'))
        hook_ret(0x426b40, rec('remote', 'ii'))
        hook_ret(0x428b90, rec('segs', 'Iiiii', rc=3))
        hook_ret(0x43e710, rec('sound', '7i2f'))
        hook_ret(0x440c90, rec('standings'))
        hook_ret(0x442030, rec('sink', '4i'))
        hook_ret(0x444e20, rec('gear', 'i'))
        hook_ret(0x445c10, rec('ghost'))
        hook_ret(0x448c30, rec('cull'))

        sp = STACK
        vm.write(sp, words(STOP) + struct.pack('<d', elapsed))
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

        final_accum = round(struct.unpack('<d', bytes(uc.mem_read(0x54f948, 8)))[0], 10)
        final_parity = struct.unpack('<I', bytes(uc.mem_read(0x5531b8, 4)))[0]
        final_sel = struct.unpack('<I', bytes(uc.mem_read(0x563d44, 4)))[0]
        vis = struct.unpack('<i', bytes(uc.mem_read(0x63c5d8, 4)))[0]
        r_snaps = []
        for i in range(n):
            b = bytes(uc.mem_read(RACERS + i * RACER_STRIDE, 0x5d4))
            r_snaps.append((
                [round(struct.unpack_from('<d', b, o)[0], 6) for o in (0x00, 0x10, 0x18, 0x28, 0x88, 0x90, 0x98, 0xa0, 0xf8, 0x100, 0x118, 0x5cc)],
                [struct.unpack_from('<i', b, o)[0] for o in (0x270, 0x278, 0x2f8, 0x558, 0x55c, 0x560, 0x57c)],
            ))
        return dict(final=dict(accum=final_accum, parity=final_parity, sel=final_sel, vis=vis, racers=r_snaps),
                    accesses=events)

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
    oracle = CoordinatorOracle()
    owner = 'decomp/src/race_collision_coordinator.c'
    run_contract_v2(
        'race-collision-coordinator-v1', owner, owner, '_Race_StepPhysicsFrame',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '        g_physicsStepToggle ^= 1;',
            '^= 1;',
            '^= 0;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
