"""Differential contract for Race_UpdateChaseCamera (race_chase_camera.c)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x43c910
EXTENT = 2801
BODY_HASH = 'cfe967f8a28ce322296341e4f8c550f5c8ddc8ca04458187363492f2bf829f91'

CONFIGS = 0x710000
RACERS = 0x711000
ROADS = 0x716000
SEGS = 0x717000
END = 0x718000

DATA = {
    '_g_RaceTimer_P2': 0x552e48,
    '_g_pVehicleConfigs': 0x5daff4,
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_CameraShakeActive': 0x4949e0,
    '_g_TrackSegmentTable': 0x552e40,
    '_g_chaseNegativeHalf': 0x47a6e0,
    '_g_chaseHalf': 0x47a6e8,
    '_g_chasePi': 0x47a6f0,
    '_g_chaseDecay': 0x47a6f8,
    '_g_chaseRollTarget': 0x47a700,
    '_g_chaseRollRate': 0x47a708,
    '_g_chaseTwoPi': 0x47a710,
    '_g_chaseNegativePi': 0x47a718,
    '_g_chaseAngleRate': 0x47a720,
    '_g_chaseAngleScale': 0x47a728,
    '_g_chaseAngleOrigin': 0x47a730,
    '_g_chaseFullTurn': 0x47a738,
    '_g_chaseLastAngle': 0x47a740,
    '_g_chaseHalfPi': 0x47a748,
    '_g_chaseTwo': 0x47a750,
    '_g_chaseOne': 0x47a758,
    '_g_chaseLookaheadScale': 0x47a760,
    '_g_chasePitchScale': 0x47a768,
    '_g_chaseNegativeFullTurn': 0x47a770,
    '_g_chaseThree': 0x47a778,
    '_g_chaseThird': 0x47a780,
    '_g_chaseNegativeThird': 0x47a788,
    '_g_chaseNegativeTwo': 0x47a790,
    '_g_chaseHeightFloor': 0x47a798,
    '_g_chaseDistanceTarget': 0x47a7a0,
    '_g_chaseDistanceRate': 0x47a7a8,
}
CALLS = {'__ftol': FTOL}

CASES = [
    ('normal-forward', dict(timer=1.0, yaw=0.5, pitch=0.1, dist=300, min_h=100, height=250.0,
                            special=0, road_idx=0, road_mode=0, seg_class=0, state354=0)),
    ('reverse-road-neg-timer', dict(timer=-1.0, yaw=2.2, pitch=-0.2, dist=450, min_h=50, height=180.0,
                                    special=0, road_idx=-1, road_mode=0, seg_class=5, state354=1)),
    ('road-mode-3-slope-15', dict(timer=0.0, yaw=0.1, pitch=0.3, dist=200, min_h=120, height=400.0,
                                  special=0, road_idx=1, road_mode=3, seg_class=15, state354=0)),
    ('special-frozen-pitch', dict(timer=2.0, yaw=5.8, pitch=0.4, dist=350, min_h=80, height=150.0,
                                  special=1, road_idx=0, road_mode=0, seg_class=25, state354=0,
                                  special_state=1, pitch_frozen=1)),
    ('special-no-update', dict(timer=0.5, yaw=1.0, pitch=0.0, dist=500, min_h=0, height=220.0,
                               special=1, road_idx=0, road_mode=0, seg_class=1, state354=1,
                               special_state=0)),
    ('shake-reset-high', dict(timer=1.0, yaw=0.0, pitch=0.0, dist=380, min_h=10, height=300.0,
                              special=0, road_idx=0, road_mode=0, seg_class=10, state354=0,
                              smooth=4000.0)),
]


class ChaseCameraOracle:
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
        vm = ReusableEmulator(BASE, self.image, [(CONFIGS, bytes(END - CONFIGS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, timer, yaw, pitch, dist, min_h, height,
                special, road_idx, road_mode, seg_class, state354,
                special_state=0, pitch_frozen=0, smooth=0.0):
        vm.reset()
        uc = vm.uc
        vm.write(CONFIGS, b'\x00' * 0x1000)
        vm.write(RACERS, b'\x00' * 0x1000)
        vm.write(ROADS, b'\x00' * 0x1000)
        vm.write(SEGS, b'\x00' * 0x1000)
        vm.write(0x552e48, struct.pack('<d', timer))
        vm.write(0x5daff4, words(CONFIGS))
        vm.write(0x5285c0, words(0))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x552f60, words(ROADS))
        vm.write(0x4949e0, words(1))
        vm.write(0x552e40, words(SEGS))

        vm.write(CONFIGS + 0x00, struct.pack('<d', height))
        vm.write(CONFIGS + 0x08, struct.pack('<d', yaw))
        vm.write(CONFIGS + 0x28, struct.pack('<d', yaw + 1.0))
        vm.write(CONFIGS + 0x30, struct.pack('<d', 10.0))
        vm.write(CONFIGS + 0x48, struct.pack('<d', smooth))
        vm.write(CONFIGS + 0x50, struct.pack('<ii', min_h, dist))
        vm.write(CONFIGS + 0xa8, struct.pack('<d', yaw + 0.1))
        vm.write(CONFIGS + 0xb0, struct.pack('<d', 0.05))
        vm.write(CONFIGS + 0xb8, struct.pack('<d', 3.0))
        vm.write(CONFIGS + 0xc0, struct.pack('<d', 20.0))

        vm.write(RACERS + 0x00, struct.pack('<ddd', 100.0, 50.0, 200.0))
        vm.write(RACERS + 0xf8, struct.pack('<d', yaw))
        vm.write(RACERS + 0x110, struct.pack('<dd', pitch, 6.0))
        vm.write(RACERS + 0x354, struct.pack('<i', state354))
        vm.write(RACERS + 0x364, struct.pack('<i', road_idx))
        vm.write(RACERS + 0x36c, struct.pack('<i', road_mode))
        vm.write(RACERS + 0x528, struct.pack('<i', special))
        vm.write(RACERS + 0x554, struct.pack('<i', pitch_frozen))
        vm.write(RACERS + 0x604, struct.pack('<i', special_state))

        for i in (0, 1):
            vm.write(ROADS + i * 24, struct.pack('<idid', 1, 0.25, 1, 0.75))
        vm.write(SEGS + 1 * 12 + 4, struct.pack('<i', seg_class))

        vm.write(STACK, words(STOP))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults, f'original={original} faults={faults} eip={hex(uc.reg_read(UC_X86_REG_EIP))}'
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        height_out = struct.unpack('<d', bytes(uc.mem_read(CONFIGS + 0x00, 8)))[0]
        yaw_out = struct.unpack('<d', bytes(uc.mem_read(CONFIGS + 0x08, 8)))[0]
        smooth_out = struct.unpack('<d', bytes(uc.mem_read(CONFIGS + 0x48, 8)))[0]
        dist_out = struct.unpack('<i', bytes(uc.mem_read(CONFIGS + 0x54, 4)))[0]
        shake_out = struct.unpack('<i', bytes(uc.mem_read(0x4949e0, 4)))[0]
        return dict(final=dict(height=height_out, yaw=yaw_out, smooth=smooth_out,
                               dist=dist_out, shake=shake_out), accesses=[])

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
    oracle = ChaseCameraOracle()
    owner = 'decomp/src/race_chase_camera.c'
    run_contract_v2(
        'race-chase-camera-v1', owner, owner, '_Race_UpdateChaseCamera',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('cfg->distance = (int32_t)(((lookahead * g_chaseNegativeTwo + g_chaseDistanceTarget) -\n            old_distance) * g_chaseDistanceRate + old_distance);',
                      '+ old_distance', '+ old_distance + g_chaseDistanceTarget')},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
