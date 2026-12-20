"""Differential contract for Race_UpdateWreckParticleType7 (race_vehicle_wreck.c)."""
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

ENTRY = 0x4307b0
EXTENT = 5446
BODY_HASH = '3274ec7ce1343195919e6437ea201d4c16154173eb14345ba61c8d507b41fda6'

PART = 0x760000
RACERS = 0x761000
PLAYERS = 0x76b000
DESCS = 0x76c000
PLACES = 0x76d000
MESH = 0x76e000
ROADS = 0x76f000
END = 0x771000

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_NumRacers': 0x6192f0,
    '_g_TrackSplineCount': 0x5287f8,
    '_g_pActiveMSH': 0x525e60,
    '_g_pActivePLC': 0x54f9cc,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pRaceCarDescriptors5DB02C': 0x5db02c,
    '_g_pRaceModel7Descriptors552F70': 0x552f70,
    '_g_pRaceShadowDescriptors552F20': 0x552f20,
    '_g_pRaceWheelDescriptors552FBC': 0x552fbc,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_raceCheckpointTextureRects': 0x497ef8,
    '_g_raceObjectUpdateSuppression54F930': 0x54f930,
    '_g_raceParticleScratch': 0x639330,
    '_g_raceWreck7AngleRange': 0x47a280,
    '_g_raceWreck7FixedScale': 0x47a278,
    '_g_raceWreck7FullTurn': 0x47a298,
    '_g_raceWreck7HalfPi': 0x47a288,
    '_g_raceWreck7NegativePi': 0x47a2b0,
    '_g_raceWreck7PhaseScale': 0x47a2a0,
    '_g_raceWreck7Pi': 0x47a2a8,
    '_g_raceWreck7Separation': 0x47a2b8,
    '_g_raceWreck7Zero': 0x47a290,
}
CALLS = {
    '_Audio_ResolveVoiceHandle': 0x457aa0,
    '_Lisa_MoveDynamicObject': 0x446eb0,
    '_Race_PlaySpatialSound': 0x43e710,
    '_Random_GetUnitFloat': 0x446180,
    '__ftol': FTOL,
    '_Race_PublishSceneryParticle': 0x434380,
    '_Race_LookupEasingSample': 0x4358e0,
    '_Race_UpdateVehicleObjects': 0x43d540,
    '_Lisa_RemoveObjectFromCell': 0x447150,
}

CASES = [
    ('age0-init', dict(age=0, lifetime=100, racers=1)),
    ('mid-age-idle', dict(age=50, lifetime=100, racers=1)),
    ('age-lifetime-minus-20-spawn', dict(age=80, lifetime=100, racers=1)),
    ('final-unblocked-respawn', dict(age=99, lifetime=100, racers=1)),
    ('final-blocked-by-other', dict(age=99, lifetime=100, racers=2, close_other=True)),
    ('final-far-other-respawn', dict(age=99, lifetime=100, racers=2, close_other=False)),
]


class VehicleWreckOracle:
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
        vm = ReusableEmulator(BASE, self.image, [(PART, bytes(END - PART), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        hooks = {va: self._hook(name) for name, va in self.calls.items()
                 if name not in ('__ftol', '_Race_LookupEasingSample', '_Random_GetUnitFloat')}
        add_scoped_code_hooks(vm.uc, hooks)
        return vm

    def observe(self, vm, original, age=50, lifetime=100, racers=1, close_other=False):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(PART, b'\x00' * (END - PART))
        vm.write(0x639330, b'\x00' * 100)
        vm.write(0x4bb08c, words(12345))
        vm.write(0x5285c0, words(0))
        vm.write(0x6192f0, words(racers))
        vm.write(0x5287f8, words(10))
        vm.write(0x54f930, words(0))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x5db02c, words(DESCS))
        vm.write(0x552f70, words(DESCS))
        vm.write(0x552f20, words(DESCS))
        vm.write(0x552fbc, words(DESCS))
        vm.write(0x54f9cc, words(PLACES))
        vm.write(0x525e60, words(MESH))
        vm.write(0x552f60, words(ROADS))

        # Particle struct: type=+0, pos_x/y/z=+4/8/12, vel_x(idx)/vel_y(age)/vel_z(life)=+16/20/24
        vm.write(PART, struct.pack('<7i', 7, 100, 50, 200, 0, age, lifetime))

        # Racer 0 position and start interpolation state
        vm.write(RACERS + 0x00, struct.pack('<ddd', 10.0, 20.0, 30.0))
        vm.write(RACERS + 0xf8, struct.pack('<d', 0.5))
        vm.write(RACERS + 0x364, words(0))
        vm.write(RACERS + 0x37c, struct.pack('<d', 0.2))
        vm.write(RACERS + 0x384, struct.pack('<ddd', 0.0, 0.0, 0.0))
        if racers > 1:
            ox = 50.0 if close_other else 500.0
            vm.write(RACERS + 0x484c, struct.pack('<ddd', ox, 20.0, 30.0))

        # Minimal road/plc/msh with 1 valid triangle (material < 0x28)
        vm.write(ROADS + 48, struct.pack('<id', 0, 1.0))
        vm.write(PLACES, struct.pack('<6i', 0, 0, 0, 0, 0, 0))
        vm.write(MESH, struct.pack('<11i', 3, 1, 0, 0, 0, 100, 0, 0, 0, 0, 100))
        poly = [0] * 11
        poly[1], poly[2], poly[3] = 0, 1, 2
        vm.write(MESH + 11 * 4, struct.pack('<11i', *poly))

        vm.write(STACK, struct.pack('<IIIi', STOP, PART, 0, 0))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults, f'original={original} faults={faults} eip={hex(uc.reg_read(UC_X86_REG_EIP))}'
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        ptype = struct.unpack('<i', uc.mem_read(PART, 4))[0]
        new_age = struct.unpack('<i', uc.mem_read(PART + 20, 4))[0]
        rx = struct.unpack('<d', bytes(uc.mem_read(RACERS, 8)))[0]
        ry = struct.unpack('<d', bytes(uc.mem_read(RACERS + 8, 8)))[0]
        rz = struct.unpack('<d', bytes(uc.mem_read(RACERS + 16, 8)))[0]
        return dict(final=dict(ptype=ptype, age=new_age, rx=rx, ry=ry, rz=rz),
                    accesses=self.events)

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
    oracle = VehicleWreckOracle()
    owner = 'decomp/src/race_vehicle_wreck.c'
    run_contract_v2(
        'race-vehicle-wreck-v1', owner, owner, '_Race_UpdateWreckParticleType7',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('    age = WRECK7_ADD(age,1);', 'WRECK7_ADD(age,1)', 'WRECK7_ADD(age,2)')},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
