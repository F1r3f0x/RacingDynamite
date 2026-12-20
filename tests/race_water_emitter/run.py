"""Differential contract for Race_SpawnWaterSplashParticles (race.c water splash emitter)."""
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
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x432f20
EXTENT = 1215
BODY_HASH = '6f4e7f8909f769bbdb68605744e8426203d0b9c956ac1ae807bb97b6797ed99e'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x765000
END = 0x766000

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_raceParticleScratch': 0x639330,
    '_g_raceWaterFixedScale': 0x47a350,
    '_g_raceWaterMinimumSpeed': 0x47a340,
    '_g_raceWaterSizeBias': 0x47a378,
    '_g_raceWaterSizeRange': 0x47a370,
    '_g_raceWaterVelocityBias': 0x47a360,
    '_g_raceWaterVelocityRange': 0x47a358,
    '_g_raceWaterVelocityScale': 0x47a368,
    '_g_raceWaterWheelJitter': 0x47a348,
}
CALLS = {
    '_Random_GetUnitFloat': 0x446180,
    '__ftol': FTOL,
    '_Race_PublishSceneryParticle': 0x434380,
}

CASES = [
    ('dry-idle', dict(surfaces=(0, 0, 0, 0), speed=200.0, timer=0)),
    ('water-slow-no-trigger', dict(surfaces=(0x5a, 0, 0, 0), speed=50.0, timer=0)),
    ('water-fast-airborne', dict(surfaces=(0x5a, 0, 0, 0), speed=200.0, timer=0, airborne=1)),
    ('water-human-two-emits', dict(surfaces=(0x5a, 0, 0x5a, 0), speed=200.0, timer=0, yaw=0.4, ai=0)),
    ('water-ai-one-emit', dict(surfaces=(0, 0x5a, 0, 0x5a), speed=250.0, timer=0, yaw=1.2, ai=1)),
    ('water-countdown-only', dict(surfaces=(0, 0, 0, 0), speed=0.0, timer=3, ai=1)),
]


class WaterEmitterOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def _hook_spawn(self, uc, addr, size, _):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret, ptr = struct.unpack('<II', uc.mem_read(esp, 8))
        pkt = struct.unpack('<14i', bytes(uc.mem_read(ptr, 56)))
        self.events.append(('spawn', *pkt))
        uc.reg_write(UC_X86_REG_EAX, 0)
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {0x434380: self._hook_spawn})
        return vm

    def observe(self, vm, original, surfaces=(0, 0, 0, 0), speed=0.0, timer=0, yaw=0.0, ai=0, airborne=0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x639330, b'\x00' * 100)
        vm.write(0x4bb08c, words(12345))
        vm.write(0x5285c0, words(0))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x5daffc, words(RACERS))
        vm.write(PLAYERS + 4, words(ai))
        vm.write(RACERS + 0x00, struct.pack('<ddd', 10.0, 5.0, 20.0))
        vm.write(RACERS + 0xf8, struct.pack('<d', yaw))
        vm.write(RACERS + 0x118, struct.pack('<d', speed))
        vm.write(RACERS + 0x270, words(airborne))
        vm.write(RACERS + 0x33c, words(timer))
        vm.write(RACERS + 0x2fc, struct.pack('<4d', 1.0, 2.0, 3.0, 4.0))
        vm.write(RACERS + 0x31c, struct.pack('<4d', 0.5, 0.6, 0.7, 0.8))
        vm.write(RACERS + 0x5d8, struct.pack('<4i', *surfaces))

        sp = STACK
        vm.write(sp, words(STOP))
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

        t_out = struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x33c, 4)))[0]
        rec = list(struct.unpack('<4i', bytes(uc.mem_read(RACERS + 0x5e8, 16))))
        return dict(final=dict(timer=t_out, recent=rec, emits=len(self.events)),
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
    oracle = WaterEmitterOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-water-emitter-v1', owner, owner, '_Race_SpawnWaterSplashParticles',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            'WATER_WORD(0x33c) = 6;',
            'WATER_WORD(0x33c) = 6;',
            'WATER_WORD(0x33c) = 5;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
