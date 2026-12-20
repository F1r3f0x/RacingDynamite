"""Differential contract for Race_SpawnPeriodicExhaustParticles (race.c periodic exhaust/smoke spawner)."""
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

ENTRY = 0x444450
EXTENT = 1073
BODY_HASH = 'ede1af84bb39ba73fc0f5ffa838e10cd818ff891b215c1ee1acfacfbdaf0f561'

HEAP = 0x760000
RACERS = 0x760000
CAMS = 0x765000
END = 0x767000

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_raceEffectAngleScale': 0x47abe0,
    '_g_raceEffectChanceRange': 0x47abb8,
    '_g_raceEffectChanceScale': 0x47abc0,
    '_g_raceEffectFixedScale': 0x47abc8,
    '_g_raceEffectFrames498118': 0x498118,
    '_g_raceEffectNoiseBias': 0x47abd0,
    '_g_raceEffectPeriod': 0x47abb0,
    '_g_raceEffectVelocityScale': 0x47abd8,
    '_g_raceOrderingElapsedTime5285D8': 0x5285d8,
    '_g_raceParticleScratch': 0x639330,
}
CALLS = {
    '_Random_GetUnitFloat': 0x446180,
    '__CIfmod': 0x46991a,
    '__ftol': FTOL,
    '_Race_PublishSceneryParticle': 0x434380,
}

CASES = [
    ('skip-nonzero-period', dict(elapsed=1.0, speed=100.0, flag=1)),
    ('skip-zero-speed', dict(elapsed=3.0, speed=0.0, flag=1)),
    ('skip-flag-zero', dict(elapsed=3.0, speed=100.0, flag=0)),
    ('spawn-high-speed', dict(elapsed=6.0, speed=200.0, flag=1)),
    ('spawn-elapsed-zero', dict(elapsed=0.0, speed=150.0, flag=1)),
]


class PeriodicEffectsOracle:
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
        pkt = struct.unpack('<25i', bytes(uc.mem_read(ptr, 100)))
        self.events.append(('spawn', pkt[0], pkt[1], pkt[2], pkt[3], pkt[17], pkt[22]))
        uc.reg_write(UC_X86_REG_EAX, 0)
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x2000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {0x434380: self._hook_spawn})
        return vm

    def observe(self, vm, original, elapsed=3.0, speed=100.0, flag=1):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x639330, b'\x00' * 100)
        vm.write(0x4bb08c, words(12345))
        vm.write(0x5285c0, words(0))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x563d54, words(CAMS))
        vm.write(0x5285d8, struct.pack('<d', elapsed))
        vm.write(CAMS + 0x98, struct.pack('<d', speed))
        vm.write(RACERS + 0x00, struct.pack('<ddd', 10.0, 20.0, 30.0))
        vm.write(RACERS + 0x18, struct.pack('<ddd', 1.0, 0.0, 2.0))
        vm.write(RACERS + 0xf8, struct.pack('<ddd', 0.1, 0.0, 0.2))
        vm.write(RACERS + 0x110, struct.pack('<d', 0.3))
        vm.write(RACERS + 0x5a8, words(flag))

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

        pkt = struct.unpack('<25i', bytes(uc.mem_read(0x639330, 100)))
        return dict(final=dict(spawns=len(self.events), type=pkt[0], side=pkt[17], life=pkt[20], field_58=pkt[22]),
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
    oracle = PeriodicEffectsOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-periodic-effects-v1', owner, owner, '_Race_SpawnPeriodicExhaustParticles',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '        g_raceParticleScratch.field_58 = 50;',
            'field_58 = 50;',
            'field_58 = 99;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
