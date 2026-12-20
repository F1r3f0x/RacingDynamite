"""Differential contract for Race_UpdateWreckParticle (race.c vehicle wreck/crash timeline)."""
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

ENTRY = 0x432040
EXTENT = 2927
BODY_HASH = 'd2cd42c7eaff60d3ee4fb8a4aa2f4bcd2d18f3a1268b7210ff74c3911d4beb31'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x76a000
DESCS = 0x76b000
PART = 0x76c000
VOICE = 0x76c200
ROAD = 0x76c400
PLC = 0x76c600
MSH = 0x76c800
END = 0x76d000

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
    '_g_raceObjectUpdateSuppression54F930': 0x54f930,
    '_g_raceParticleScratch': 0x639330,
    '_g_raceWreckAngleRange': 0x47a2f0,
    '_g_raceWreckFall': 0x47a2d0,
    '_g_raceWreckFixedScale': 0x47a2f8,
    '_g_raceWreckFullTurn': 0x47a310,
    '_g_raceWreckHalfPi': 0x47a300,
    '_g_raceWreckNegativePi': 0x47a328,
    '_g_raceWreckPhaseScale': 0x47a318,
    '_g_raceWreckPi': 0x47a320,
    '_g_raceWreckPitch': 0x47a2d8,
    '_g_raceWreckRise': 0x47a2c8,
    '_g_raceWreckRoll': 0x47a2e0,
    '_g_raceWreckSeparation': 0x47a330,
    '_g_raceWreckTrigger': 0x47a2e8,
    '_g_raceWreckZero': 0x47a308,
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
    ('age0-init-stop-voices', dict(age=0, life=100, v1=1, v2=1)),
    ('age15-fall-step', dict(age=15, life=100)),
    ('age30-hide-objects', dict(age=30, life=100, rstate=1, model=7)),
    ('lifetime-minus-20-debris', dict(age=80, life=100, node=0)),
    ('recover-track-forward', dict(age=70, life=100, node=0, yaw=0.2)),
    ('recover-expire-unblocked', dict(age=99, life=100, node=0, rstate=0)),
    ('recover-expire-blocked-finish', dict(age=99, life=100, node=0, finished=1)),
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

    def _hook(self, name, ret_eax=0):
        def fn(uc, addr, size, _):
            esp = uc.reg_read(UC_X86_REG_ESP)
            ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
            self.events.append(name)
            uc.reg_write(UC_X86_REG_EAX, ret_eax)
            uc.reg_write(UC_X86_REG_EIP, ret)
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
        return fn

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {
            0x457aa0: self._hook('voice', VOICE),
            0x446eb0: self._hook('move'),
            0x43e710: self._hook('sound'),
            0x434380: self._hook('spawn'),
            0x43d540: self._hook('objs'),
            0x447150: self._hook('hide'),
        })
        return vm

    def observe(self, vm, original, age=0, life=100, v1=0, v2=0, rstate=0, model=0, node=0, yaw=0.0, finished=0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x4bb08c, words(12345))
        vm.write(0x5285c0, words(0))
        vm.write(0x6192f0, words(1))
        vm.write(0x5287f8, words(10))
        vm.write(0x525e60, words(MSH))
        vm.write(0x54f9cc, words(PLC))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x5db02c, words(DESCS))
        vm.write(0x552f70, words(DESCS))
        vm.write(0x552f20, words(DESCS))
        vm.write(0x552fbc, words(DESCS))
        vm.write(0x552f60, words(ROAD))
        vm.write(0x54f930, words(0))
        vm.write(PLAYERS + 0, words(model))
        for i in range(4):
            vm.write(DESCS + i * 32 + 0x1c, words(rstate))
        vm.write(RACERS + 0x00, struct.pack('<ddd', 100.0, 50.0, 200.0))
        vm.write(RACERS + 0xf8, struct.pack('<d', yaw))
        vm.write(RACERS + 0x298, words(v1, v2))
        vm.write(RACERS + 0x364, words(node))
        vm.write(RACERS + 0x37c, struct.pack('<d', yaw))
        vm.write(RACERS + 0x384, struct.pack('<ddd', 90.0, 40.0, 190.0))
        vm.write(RACERS + 0x528, words(finished))
        # Seed road sequence & simple mesh with 1 qualifying triangle
        vm.write(ROAD + 48, words(0))
        vm.write(ROAD + 52, struct.pack('<d', 1.9))
        vm.write(PLC + 0, words(0, 0, 0, 100, 20, 300))
        vm.write(MSH + 0, words(3, 1))
        vm.write(MSH + 8, struct.pack('<9i', 0, 0, 0, 30, 0, 0, 0, 0, 30))
        vm.write(MSH + 44, words(0x100000, 0, 1, 2))
        vm.write(PART + 0, struct.pack('<7i', 1, 10, 20, 30, 0, age, life))

        sp = STACK
        vm.write(sp, words(STOP, PART, 0))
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

        ptype = struct.unpack('<i', bytes(uc.mem_read(PART + 0, 4)))[0]
        age_out = struct.unpack('<i', bytes(uc.mem_read(PART + 20, 4)))[0]
        pos = list(struct.unpack('<3d', bytes(uc.mem_read(RACERS + 0x00, 24))))
        yaw_out = struct.unpack('<d', bytes(uc.mem_read(RACERS + 0xf8, 8)))[0]
        f538 = struct.unpack('<I', bytes(uc.mem_read(RACERS + 0x538, 4)))[0]
        return dict(final=dict(ptype=ptype, age=age_out, pos=pos, yaw=yaw_out, f538=f538),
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
    oracle = VehicleWreckOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-vehicle-wreck-full-v1', owner, owner, '_Race_UpdateWreckParticle',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    racer = WRECK_RACER(); WRECK_WORD(racer,0x534) = 0; WRECK_WORD(racer,0x538) = 0x40590000;\n    racer = WRECK_RACER(); WRECK_WORD(racer,0x53c) = 0;',
            '0x40590000',
            '0x40590001',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
