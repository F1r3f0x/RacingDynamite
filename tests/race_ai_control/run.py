"""Differential contract for Race_UpdateAiController (race_ai_control.c)."""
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

ENTRY = 0x4134e0
EXTENT = 5749
BODY_HASH = '9cf8ff7e6c23da7206e3013f8b66dbc0e977186cbd335fe9e7cf941d56f40b5e'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x76a000
CAMERAS = 0x76a200
STATS = 0x76a600
ROADS = 0x76a800
TOP = 0x76b800
TOP_B = 0x76bc00
PTRS = 0x76c000
PTRS_B = 0x76d000
NODES = 0x76e000
END = 0x774000

RACER_STRIDE = 0x484c
PLAYER_STRIDE = 0x4c
CAM_STRIDE = 0x1d0
STATS_STRIDE = 0x7c
N_SEC = 160

DATA = {
    '_g_CurrentTrackIndex': 0x552fc4,
    '_g_NumRacers': 0x6192f0,
    '_g_SplineResultRail': 0x63a152,
    '_g_SplineResultSection': 0x63a150,
    '_g_TrackSplineCount': 0x5287f8,
    '_g_aiControlAccelerationScale': 0x479610,
    '_g_aiControlActionCurvatureBase': 0x479748,
    '_g_aiControlActionCurvatureScale': 0x479740,
    '_g_aiControlActionSteeringBase': 0x479758,
    '_g_aiControlActionSteeringScale': 0x479750,
    '_g_aiControlAlternateModelScale': 0x479658,
    '_g_aiControlCurvatureBase': 0x4795c8,
    '_g_aiControlCurvatureScale': 0x4795d0,
    '_g_aiControlDecisionBase': 0x479580,
    '_g_aiControlDecisionBias': 0x479578,
    '_g_aiControlDecisionPercent': 0x479588,
    '_g_aiControlDecisionThreshold': 0x479590,
    '_g_aiControlDifficultyOneScale': 0x479660,
    '_g_aiControlDifficultyThreeScale': 0x479668,
    '_g_aiControlGripBase': 0x4795d8,
    '_g_aiControlGripScale': 0x4795c0,
    '_g_aiControlHalf': 0x4795f0,
    '_g_aiControlHalfPi': 0x479680,
    '_g_aiControlHeadingBlend': 0x479640,
    '_g_aiControlHeadingDifferenceLimit': 0x479648,
    '_g_aiControlHundred': 0x479620,
    '_g_aiControlKphScale': 0x479638,
    '_g_aiControlLookaheadScale': 0x4795b8,
    '_g_aiControlMinimumSpeed': 0x479600,
    '_g_aiControlModelSteeringScale': 0x479650,
    '_g_aiControlNegativeHundred': 0x479670,
    '_g_aiControlNegativePi': 0x4795a0,
    '_g_aiControlNegativeRecoverySteering': 0x479728,
    '_g_aiControlNegativeThree': 0x4796a0,
    '_g_aiControlNegativeTurnDivisor': 0x4796e0,
    '_g_aiControlNegativeTurnTarget': 0x4796d8,
    '_g_aiControlNoSpeedLimit': 0x479628,
    '_g_aiControlOne': 0x479598,
    '_g_aiControlOppositeLine': 0x4796b0,
    '_g_aiControlOvertakeMaximumAngle': 0x479690,
    '_g_aiControlOvertakeMinimumAngle': 0x479688,
    '_g_aiControlOvertakeRange': 0x479698,
    '_g_aiControlOvertakeSteeringScale': 0x4796a8,
    '_g_aiControlPi': 0x4795b0,
    '_g_aiControlPositiveTurnDivisor': 0x4796d0,
    '_g_aiControlQuarter': 0x479618,
    '_g_aiControlRandomScale': 0x479570,
    '_g_aiControlRecoveryAngleLimit': 0x4796f8,
    '_g_aiControlRecoveryEnd': 0x479738,
    '_g_aiControlRecoveryReset': 0x479710,
    '_g_aiControlRecoveryReverse': 0x479718,
    '_g_aiControlRecoverySpeedLimit': 0x479700,
    '_g_aiControlRecoveryStart': 0x479708,
    '_g_aiControlRecoverySteering': 0x479730,
    '_g_aiControlRecoveryStraight': 0x479720,
    '_g_aiControlReverseSteeringBase': 0x4796f0,
    '_g_aiControlReverseSteeringStep': 0x4796e8,
    '_g_aiControlSameLine': 0x4796b8,
    '_g_aiControlSegmentLength': 0x4795e0,
    '_g_aiControlSlopeScale': 0x4795e8,
    '_g_aiControlSpecialSpeedLimit': 0x479630,
    '_g_aiControlSpeedRange': 0x479608,
    '_g_aiControlSpeedScale': 0x4795f8,
    '_g_aiControlTurn': 0x4795a8,
    '_g_aiControlTurnFactorLimit': 0x4796c0,
    '_g_aiControlTurnTarget': 0x4796c8,
    '_g_aiControlZero': 0x479568,
    '_g_aiDecisionPoints': 0x4937d8,
    '_g_aiLookaheadOffsets': 0x4937c8,
    '_g_aiSpeedLimits': 0x493880,
    '_g_gameSavedSettings': 0x6393a0,
    '_g_menuDebugY': 0x63a02c,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pRacerStats': 0x63a018,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_pTrackSplinePointers': 0x63a024,
    '_g_pTrackSplinePointersB': 0x63a158,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_physicsGroundGrip': 0x4972d0,
    '_g_trackSplineOrder': 0x4c5488,
}

CALLS = {
    '_Menu_FindTrackSplineNode': 0x4160b0,
    '_Race_ApplyVehicleControlSink': 0x442030,
    '_rand': 0x4694e0,
    '__ftol': FTOL,
}

CASES = [
    ('normal-straight-track0', dict(track=0, sec=10, model=0, diff=0)),
    ('negative-sec-rail1', dict(track=0, sec=-10, model=5, diff=1)),
    ('decision-point-prob-50', dict(track=0, sec=50, model=8, diff=2, rng=16384)),
    ('speed-limit-brake-route', dict(track=1, sec=142, cam_spd=60.0, spd=130.0, diff=3)),
    ('speed-limit-500-action', dict(track=2, sec=78, boost=100.0, diff=0)),
    ('overtake-nearby-racer', dict(track=0, sec=10, n_racers=2, other_x=420.0, other_z=10.0, other_prog=0.5)),
    ('recovery-straight-window', dict(track=0, sec=10, recov=45, cam_spd=2.0, n_racers=1)),
    ('recovery-steer-track4-special', dict(track=4, sec=0x3e, recov=60, cam_spd=2.0, n_racers=1)),
    ('reverse-steering-timer558', dict(track=0, sec=10, timer558=10, diff=0)),
    ('track0-oob-section-clamp', dict(track=0, sec=200, prev_sec=0x55)),
    ('switch-mode-1-split-rail', dict(track=0, sec=12, sw=1, has_r1=1)),
    ('action-suppressed-track0', dict(track=0, sec=0x5d, boost=100.0)),
]


class AiControlOracle:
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

    def observe(self, vm, original, track=0, sec=10, prev_sec=10, model=0, diff=0,
                rng=10000, cam_spd=20.0, spd=50.0, boost=0.0, n_racers=1,
                other_x=5000.0, other_z=5000.0, other_prog=0.0, recov=0,
                timer558=0, sw=0, has_r1=0):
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

        def do_spline(uc_, sp_):
            s_arg, r_arg, d_arg = struct.unpack('<3h', struct.pack('<3H', *[v & 0xffff for v in struct.unpack('<3I', bytes(uc_.mem_read(sp_ + 4, 12)))]))
            uc_.mem_write(0x63a150, struct.pack('<hh', max(0, min(N_SEC - 1, s_arg)), 0))
            events.append(('spline', s_arg, r_arg, d_arg))
            return 0

        def do_sink(uc_, sp_):
            args = struct.unpack('<2I2i', bytes(uc_.mem_read(sp_ + 4, 16)))
            events.append(('sink', *args))
            return 0

        def do_rand(uc_, sp_):
            events.append(('rand',))
            return rng

        vm.write(HEAP, b'\x00' * (END - HEAP))
        for i in range(N_SEC):
            na = NODES + i * 0x50
            vm.write(na + 0x00, struct.pack('<2b', 0, 1))
            vm.write(na + 0x02, struct.pack('<i', i * 40))
            vm.write(na + 0x06, struct.pack('<i', i))
            vm.write(na + 0x0a, struct.pack('<i', -10))
            vm.write(na + 0x0e, struct.pack('<i', i * 40))
            vm.write(na + 0x16, struct.pack('<i', 10))
            vm.write(na + 0x1a, struct.pack('<i', i * 40))
            vm.write(na + 0x1e, struct.pack('<i', -20))
            vm.write(na + 0x22, struct.pack('<i', i * 40))
            vm.write(na + 0x26, struct.pack('<i', 20))
            vm.write(na + 0x2e, struct.pack('<f', 0.1 * (i % 6)))
            vm.write(na + 0x4a, struct.pack('<B', sw if i == abs(sec) else 0))
            vm.write(PTRS + i * 8, struct.pack('<2I', na, na if has_r1 else 0))
            vm.write(PTRS_B + i * 8, struct.pack('<2I', na, na))
            vm.write(TOP + i * 4, struct.pack('<I', PTRS + i * 8))
            vm.write(TOP_B + i * 4, struct.pack('<I', PTRS_B + i * 8))
            vm.write(ROADS + i * 24, struct.pack('<6i', 1, 0, 0, 1, 0, 0))

        ra = RACERS
        pa = PLAYERS
        ca = CAMERAS
        sa = STATS
        vm.write(ra + 0x00, struct.pack('<3d', abs(sec) * 40.0, 5.0, 0.0))
        vm.write(ra + 0x48, struct.pack('<dd', abs(sec) * 40.0, 0.0))
        vm.write(ra + 0x68, struct.pack('<dd', abs(sec) * 40.0, 0.0))
        vm.write(ra + 0xf8, struct.pack('<dd', 0.2, 0.3))
        vm.write(ra + 0x118, struct.pack('<d', spd))
        vm.write(ra + 0x270, struct.pack('<i', 0))
        vm.write(ra + 0x364, struct.pack('<i', sec))
        vm.write(ra + 0x534, struct.pack('<d', boost))
        vm.write(ra + 0x558, struct.pack('<i', timer558))

        if n_racers > 1:
            r1 = RACERS + RACER_STRIDE
            s1 = STATS + STATS_STRIDE
            vm.write(r1 + 0x00, struct.pack('<3d', other_x, 5.0, other_z))
            vm.write(r1 + 0x48, struct.pack('<dd', other_x, other_z))
            vm.write(s1 + 0x58, struct.pack('<d', other_prog))

        vm.write(pa + 0x00, struct.pack('<i', model))
        vm.write(ca + 0x98, struct.pack('<d', cam_spd))
        vm.write(sa + 0x00, struct.pack('<d', 0.5))
        vm.write(sa + 0x10, struct.pack('<d', 0.8))
        vm.write(sa + 0x18, struct.pack('<d', 0.7))
        vm.write(sa + 0x20, struct.pack('<d', 0.6))
        vm.write(sa + 0x28, struct.pack('<d', 0.9))
        vm.write(sa + 0x38, struct.pack('<d', 0.5))
        vm.write(sa + 0x40, struct.pack('<d', 0.4))
        vm.write(sa + 0x60, struct.pack('<i', recov))
        vm.write(sa + 0x68, struct.pack('<i', prev_sec))

        vm.write(0x552fc4, struct.pack('<i', track))
        vm.write(0x6192f0, struct.pack('<i', n_racers))
        vm.write(0x5287f8, struct.pack('<i', N_SEC))
        vm.write(0x63a02c, struct.pack('<i', 9))
        vm.write(0x552ffc, struct.pack('<I', PLAYERS))
        vm.write(0x5daffc, struct.pack('<I', RACERS))
        vm.write(0x63a018, struct.pack('<I', STATS))
        vm.write(0x552f60, struct.pack('<I', ROADS))
        vm.write(0x63a024, struct.pack('<I', TOP))
        vm.write(0x63a158, struct.pack('<I', TOP_B))
        vm.write(0x563d54, struct.pack('<I', CAMERAS))
        vm.write(0x6393a0 + 12, struct.pack('<i', diff))

        hook_ret(0x4160b0, do_spline)
        hook_ret(0x442030, do_sink)
        hook_ret(0x4694e0, do_rand)

        sp = STACK
        vm.write(sp, words(STOP, 0))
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

        sb = bytes(uc.mem_read(STATS, 0x7c))
        return dict(
            final=dict(
                debug_y=struct.unpack('<i', bytes(uc.mem_read(0x63a02c, 4)))[0],
                long_stat=struct.unpack_from('<i', sb, 0x54)[0],
                prog=round(struct.unpack_from('<d', sb, 0x58)[0], 6),
                recov=struct.unpack_from('<i', sb, 0x60)[0],
                rail_flag=struct.unpack_from('<h', sb, 0x64)[0],
                mode_flag=struct.unpack_from('<h', sb, 0x66)[0],
                prev_sec=struct.unpack_from('<i', sb, 0x68)[0],
                rnd=round(struct.unpack_from('<d', sb, 0x6c)[0], 6),
                steer=round(struct.unpack_from('<d', sb, 0x74)[0], 6),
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
    oracle = AiControlOracle()
    owner = 'decomp/src/race_ai_control.c'
    run_contract_v2(
        'race-ai-control-v1', owner, owner, '_Race_UpdateAiController',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    g_menuDebugY = 0;',
            '= 0;',
            '= 1;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
