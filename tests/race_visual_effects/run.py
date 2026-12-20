"""Differential contract for Race_UpdateVehicleVisualEffects (race.c visual angle smoothing & HUD timers)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x435350
EXTENT = 885
BODY_HASH = 'ce0aba729a1223a06cedce94d481c33c4fbf2e62661f72dd6fe6c09589080552'

HEAP = 0x760000
RACERS = 0x760000
END = 0x76a000

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_IsSplitScreen': 0x55306c,
    '_g_NumRacers': 0x6192f0,
    '_g_PlayerCarChoice': 0x5530a8,
    '_g_RaceTimer': 0x54f980,
    '_g_gameMode527F6C': 0x527f6c,
    '_g_ghostBestTime525E44': 0x525e44,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_raceTime553090': 0x553090,
    '_g_raceTrialLimitFlag563C60': 0x563c60,
    '_g_raceVisualDegrees': 0x47a4d8,
    '_g_raceVisualEase': 0x47a4e8,
    '_g_raceVisualFinishDelay': 0x47a518,
    '_g_raceVisualHalfTurn': 0x47a4f8,
    '_g_raceVisualNegativeHalfTurn': 0x47a500,
    '_g_raceVisualPhaseLimit': 0x47a520,
    '_g_raceVisualPhaseStep': 0x47a528,
    '_g_raceVisualSplashStep': 0x47a510,
    '_g_raceVisualTenths': 0x47a4e0,
    '_g_raceVisualTurn': 0x47a4f0,
    '_g_resetHudPhase552F68': 0x552f68,
    '_g_resetHudTimers6192A0': 0x6192a0,
    '_g_resetRacePosition54F9D0': 0x54f9d0,
    '_g_resetTurbo5DB038': 0x5db038,
    '_g_variable553280': 0x553280,
}
CALLS = {
    '__CIfmod': 0x46991a,
    '_Race_SpawnWaterSplashParticles': 0x432f20,
    '_Race_UpdateWeatherGeometry': 0x434840,
}

CASES = [
    ('smooth-zero-racers', dict(racers=0, snap=0, finish=0, car=1)),
    ('smooth-normal-racer', dict(racers=1, snap=0, finish=0, car=1)),
    ('snap-normal-racer', dict(racers=1, snap=1, finish=0, car=1)),
    ('finish-advance-turbo', dict(racers=1, snap=0, finish=1, car=1, turbo=310)),
    ('finish-reverse-mode3', dict(racers=1, snap=0, finish=1, car=7, turbo=315, mode=3, pos=4, var=1)),
    ('car7-phase-step', dict(racers=1, snap=0, finish=0, car=7, phase=0.5, splash=2.0)),
]


class VisualEffectsOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def _hook(self, name):
        def fn(uc, addr, size, _):
            esp = uc.reg_read(UC_X86_REG_ESP)
            ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
            self.events.append(name)
            uc.reg_write(UC_X86_REG_EAX, 0)
            uc.reg_write(UC_X86_REG_EIP, ret)
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
        return fn

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x2000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {0x432f20: self._hook('racer_fx'), 0x434840: self._hook('world_fx')})
        return vm

    def observe(self, vm, original, racers=1, snap=0, finish=0, car=1, turbo=0, mode=0, pos=0, var=2, phase=0.0, splash=0.0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x5285c0, words(0))
        vm.write(0x55306c, words(0))
        vm.write(0x6192f0, words(racers))
        vm.write(0x5530a8, words(car))
        vm.write(0x54f980, struct.pack('<d', 200.0 if finish else 10.0))
        vm.write(0x527f6c, words(mode))
        vm.write(0x525e44, words(500))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x553090, struct.pack('<d', 10.0))
        vm.write(0x563c60, words(0))
        vm.write(0x552f68, struct.pack('<d', phase))
        vm.write(0x6192a0, b'\x00' * 80)
        vm.write(0x54f9d0, words(pos))
        vm.write(0x5db038, words(turbo))
        vm.write(0x553280, words(var))

        vm.write(RACERS + 0x108, struct.pack('<d', 0.1))
        vm.write(RACERS + 0x110, struct.pack('<d', 0.5))
        vm.write(RACERS + 0xb8, struct.pack('<d', 2.0))
        vm.write(RACERS + 0xc0, struct.pack('<d', 3.0))
        vm.write(RACERS + 0x554, words(snap))
        vm.write(RACERS + 0x584, struct.pack('<d', 10.0))
        vm.write(RACERS + 0x58c, struct.pack('<d', 20.0))
        vm.write(RACERS + 0x528, words(finish))
        vm.write(RACERS + 0x60c, struct.pack('<d', splash))

        sp = STACK
        vm.write(sp, words(STOP))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        a584 = struct.unpack('<d', bytes(uc.mem_read(RACERS + 0x584, 8)))[0]
        a58c = struct.unpack('<d', bytes(uc.mem_read(RACERS + 0x58c, 8)))[0]
        sp_out = struct.unpack('<d', bytes(uc.mem_read(RACERS + 0x60c, 8)))[0]
        ph_out = struct.unpack('<d', bytes(uc.mem_read(0x552f68, 8)))[0]
        t_out = struct.unpack('<20i', bytes(uc.mem_read(0x6192a0, 80)))
        turbo_out = struct.unpack('<i', bytes(uc.mem_read(0x5db038, 4)))[0]
        pos_out = struct.unpack('<i', bytes(uc.mem_read(0x54f9d0, 4)))[0]
        return dict(final=dict(a584=a584, a58c=a58c, sp=sp_out, ph=ph_out, t0=t_out[0], t19=t_out[19], turbo=turbo_out, pos=pos_out),
                    accesses=list(self.events))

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
    oracle = VisualEffectsOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-visual-effects-v1', owner, owner, '_Race_UpdateVehicleVisualEffects',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '        g_resetHudTimers6192A0[i] += 1;\n        g_resetHudTimers6192A0[i + 10] += 1;',
            'g_resetHudTimers6192A0[i] += 1;',
            'g_resetHudTimers6192A0[i] += 2;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
