"""Differential contract for Race_UpdateVehiclePowertrain (race.c vehicle powertrain)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x442670
EXTENT = 1778
BODY_HASH = 'c288def64223c260a3b617b56f578b3635c720445fed2ff4b9efaffda7ca7d4d'

HEAP = 0x760000
RACERS = 0x760000
CAMS = 0x765000
PLAYERS = 0x766000
END = 0x767000

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_NumRacers': 0x6192f0,
    '_g_RaceTimer_P2': 0x552e48,
    '_g_gameMode527F6C': 0x527f6c,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_raceOrderingElapsedTime5285D8': 0x5285d8,
    '_g_racePowertrainAngleHigh': 0x47aa40,
    '_g_racePowertrainAngleLow': 0x47aa38,
    '_g_racePowertrainBoostEnabled': 0x4949c0,
    '_g_racePowertrainBoostInterval': 0x47aa50,
    '_g_racePowertrainCoastScale': 0x47aa88,
    '_g_racePowertrainFinishDelay': 0x47aa30,
    '_g_racePowertrainForceBlend': 0x47aa80,
    '_g_racePowertrainForceScale': 0x47aa70,
    '_g_racePowertrainParameters': 0x492568,
    '_g_racePowertrainRpmBlend': 0x47aaa0,
    '_g_racePowertrainRpmLimit': 0x47aa58,
    '_g_racePowertrainRpmScale': 0x47aa98,
    '_g_racePowertrainRpmSpeed': 0x47aaa8,
    '_g_racePowertrainRpmTarget': 0x47aab0,
    '_g_racePowertrainSlipSpeed': 0x47aa48,
    '_g_racePowertrainSpeedScale': 0x47aa28,
    '_g_racePowertrainStyleDivisors': 0x4929e8,
    '_g_racePowertrainThrottleScale': 0x47aa78,
    '_g_racePowertrainTimerSentinel': 0x47aa90,
    '_g_raceTime553090': 0x553090,
    '_g_raceTorqueCurves': 0x54f9f0,
    '_g_raceTrackStyle563CE8': 0x563ce8,
}
CALLS = {
    '__ftol': FTOL,
}

CASES = [
    ('forward-full-throttle', dict(throttle=80, mode=0, gear=1, speed=20.0, timer=-1.0)),
    ('zero-throttle-coast', dict(throttle=0, mode=0, gear=1, speed=30.0, timer=-1.0)),
    ('reverse-moving-forward', dict(throttle=60, mode=0, gear=0, speed=15.0, timer=-1.0)),
    ('ai-throttle-remap', dict(throttle=60, mode=1, gear=1, speed=10.0, p8=2, ai=1, timer=-1.0)),
    ('slip-angle-reset', dict(throttle=70, mode=0, gear=1, speed=10.0, angle=0.5, slip=100.0, timer=-1.0)),
    ('boost-update', dict(throttle=90, mode=0, gear=1, speed=10.0, boost=1, elapsed=20.0, timer=-1.0)),
    ('finish-cut-throttle', dict(throttle=90, mode=0, gear=1, speed=10.0, finished=1, timer=-1.0, rtime=100.0)),
    ('rpm-sentinel-blend', dict(throttle=40, mode=0, gear=1, speed=10.0, timer=5.0, airborne=1)),
]


class PowertrainOracle:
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

    def observe(self, vm, original, throttle=80, mode=0, gear=1, speed=20.0, timer=-1.0,
                p8=0, ai=0, angle=0.0, slip=0.0, boost=0, elapsed=0.0, finished=0, rtime=0.0, airborne=0):
        vm.reset()
        uc = vm.uc
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x5285c0, words(0))
        vm.write(0x6192f0, words(4))
        vm.write(0x552e48, struct.pack('<d', timer))
        vm.write(0x527f6c, words(0))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x563d54, words(CAMS))
        vm.write(0x5285d8, struct.pack('<d', elapsed))
        vm.write(0x4949c0, words(boost))
        vm.write(0x553090, struct.pack('<d', rtime))
        vm.write(0x563ce8, words(0))
        # Seed torque curve for model 0, gear 0..2
        curve = struct.pack('<200h', *[50] * 200)
        vm.write(0x54f9f0 + gear * 400, curve)

        vm.write(PLAYERS + 0, words(0, ai, p8))
        vm.write(CAMS + 0x98, struct.pack('<d', speed))
        vm.write(CAMS + 0xd8, struct.pack('<d', 100.0))
        vm.write(RACERS + 0x90, struct.pack('<d', angle))
        vm.write(RACERS + 0x118, struct.pack('<d', slip))
        vm.write(RACERS + 0x27c, words(gear))
        vm.write(RACERS + 0x288, struct.pack('<d', 10.0))
        vm.write(RACERS + 0x298, words(airborne))
        vm.write(RACERS + 0x39c, words(3))
        vm.write(RACERS + 0x3a0, words(1))
        vm.write(RACERS + 0x3a4, struct.pack('<d', 5.0))
        vm.write(RACERS + 0x524, words(10))
        vm.write(RACERS + 0x528, words(finished))
        vm.write(RACERS + 0x59c, struct.pack('<d', 0.0))

        sp = STACK
        vm.write(sp, words(STOP, throttle & 0xffffffff, mode & 0xffffffff))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        d8 = struct.unpack('<d', bytes(uc.mem_read(CAMS + 0xd8, 8)))[0]
        rpm = struct.unpack('<d', bytes(uc.mem_read(RACERS + 0x288, 8)))[0]
        b594 = struct.unpack('<d', bytes(uc.mem_read(RACERS + 0x594, 8)))[0]
        f5a8 = struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x5a8, 4)))[0]
        f2f8 = struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x2f8, 4)))[0]
        f51c = struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x51c, 4)))[0]
        f520 = struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x520, 4)))[0]
        return dict(final=dict(d8=d8, rpm=rpm, b594=b594, f5a8=f5a8, f2f8=f2f8, f51c=f51c, f520=f520),
                    accesses=[])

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
    oracle = PowertrainOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-powertrain-v1', owner, owner, '_Race_UpdateVehiclePowertrain',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            'POWERTRAIN_WORD(racer, 0x5a8) = (throttle > 50) ? 1 : 0;',
            '? 1 : 0;',
            '? 2 : 0;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
