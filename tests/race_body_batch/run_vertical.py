"""Differential contract for Race_IntegrateVerticalBody (vertical body update & landing)."""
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
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x423aa0
EXTENT = 1013
BODY_HASH = '2795ab8bfc7b575acfcaac42f0a245c9d215d17084324768bb65e6286cbc2d30'
PUBLISH = 0x434380
SOUND = 0x43e710
RACERS = 0x710000
END = 0x720000
SCRATCH = 0x639330
DATA = {
    '_g_NumRacers': 0x6192f0,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_raceParticleScratch': SCRATCH,
    '_g_raceVerticalSlowLimit': 0x479b30,
    '_g_raceVerticalSlopeLimit': 0x479b38,
    '_g_raceVerticalSlopeScale': 0x479b48,
    '_g_raceVerticalGravity': 0x479b50,
    '_g_raceVerticalRideHeight': 0x479b58,
    '_g_raceVerticalBounceThreshold': 0x479b60,
    '_g_raceVerticalHardBounce': 0x479b68,
    '_g_raceVerticalSoftBounce': 0x479b70,
    '_g_raceVerticalBounceFloor': 0x479b78,
    '_g_raceVerticalFatalSlope': 0x479b80,
    '_g_raceVerticalFixed': 0x479b88,
    '_g_raceVerticalVolumeScale': 0x479b90,
    '_g_raceVerticalVolumeBias': 0x479b98,
}
CALLS = {'__ftol': FTOL, '_Race_PublishSceneryParticle': PUBLISH, '_Race_PlaySpatialSound': SOUND}


class VerticalBodyOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(RACERS, bytes(END - RACERS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {PUBLISH: self.on_publish, SOUND: self.on_sound})
        return vm

    def on_publish(self, uc, pc, size, data):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
        ptr = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        self.events.append(('pub', bytes(uc.mem_read(ptr, 32)).hex()))
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def on_sound(self, uc, pc, size, data):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
        args = struct.unpack('<7I2f', uc.mem_read(esp + 4, 36))
        self.events.append(('snd', args))
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def observe(self, vm, original, *, index=0, num_racers=2, y=10.0, vy=0.0,
                g0=10.0, g1=10.0, speed=0.0, air=0, surf=0, flag274=0,
                finish0=0, cam_block=0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(0x6192f0, words(num_racers))
        vm.write(0x5daffc, words(RACERS))
        vm.write(SCRATCH, b'\x5a' * 100)
        vm.write(RACERS, bytes(18508 * 2))
        r = RACERS + index * 18508
        vm.write(r + 0x00, struct.pack('<d', 12.0))
        vm.write(r + 0x08, struct.pack('<d', y))
        vm.write(r + 0x10, struct.pack('<d', 34.0))
        vm.write(r + 0x20, struct.pack('<d', vy))
        vm.write(r + 0x48, struct.pack('<d', 1.5))
        vm.write(r + 0x50, struct.pack('<d', 2.5))
        vm.write(r + 0x118, struct.pack('<d', speed))
        vm.write(r + 0x120, struct.pack('<d', g0))
        vm.write(r + 0x128, struct.pack('<d', g1))
        vm.write(r + 0x170, words(surf))
        vm.write(r + 0x270, words(air))
        vm.write(r + 0x274, words(flag274))
        vm.write(RACERS + 0x528, words(finish0))
        vm.write(RACERS + 0x604, words(cam_block))
        vm.write(STACK, words(STOP, index))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(
            final=dict(
                racers=digest(uc.mem_read(RACERS, 18508 * 2)),
                scratch=digest(uc.mem_read(SCRATCH, 100)),
            ),
            accesses=self.events,
        )

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in fixtures():
            orig = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


def fixtures():
    yield 'grounded-normal', dict()
    yield 'grounded-slow-steep-clamp', dict(speed=10.0, g0=0.0, g1=10.0)
    yield 'grounded-slope-scale-clamp', dict(speed=10.0, g0=0.0, g1=1.0)
    yield 'airborne-falling', dict(y=100.0, vy=1.0, air=1)
    yield 'landing-soft', dict(y=10.0, vy=5.0, air=1)
    yield 'landing-hard', dict(y=10.0, vy=20.0, air=1)
    yield 'landing-floor-clamp', dict(y=10.0, vy=100.0, air=1)
    yield 'landing-blowup-100', dict(y=10.0, vy=20.0, air=1, surf=0x64)
    yield 'landing-blowup-range-a', dict(y=10.0, vy=20.0, air=1, surf=0x70, flag274=1)
    yield 'landing-blowup-range-b', dict(y=10.0, vy=20.0, air=1, surf=0x16, flag274=1)
    yield 'landing-fatal-slope', dict(y=10.0, vy=20.0, air=1, g0=40.0, g1=0.0, speed=100.0)
    yield 'landing-water-101', dict(y=10.0, vy=20.0, air=1, surf=0x65)
    yield 'landing-water-range-a', dict(y=10.0, vy=20.0, air=1, surf=0x85, flag274=1)
    yield 'landing-water-range-b', dict(y=10.0, vy=20.0, air=1, surf=0x20, flag274=1)
    yield 'landing-both-130', dict(y=10.0, vy=20.0, air=1, surf=0x82, flag274=1)
    yield 'landing-vol-clamp', dict(y=10.0, vy=2000.0, air=1)
    yield 'finished-reset-y', dict(finish0=1, cam_block=1, num_racers=2)
    yield 'racer-1', dict(index=1, y=10.0, vy=5.0, air=1)


if __name__ == '__main__':
    oracle = VerticalBodyOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-vertical-body-v1', owner, owner, '_Race_IntegrateVerticalBody',
        Path(__file__).with_name('caller_vertical.c'), oracle,
        {'negative': ('*(double *)(racer + 0x08) = ride;', 'ride', 'ride + 1.0')},
        emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
        targets=CALLS, check_linked_hook=linked_body,
    )
