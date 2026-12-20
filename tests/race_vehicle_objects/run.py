"""Differential contract for Race_UpdateVehicleObjects (race.c vehicle body/wheel/shadow/name descriptor update)."""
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

ENTRY = 0x43d540
EXTENT = 2398
BODY_HASH = '8b02a57ef2575ad175ce322e26563f1f28a49a0f34b5ee09de89655f1ad5da94'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x76a000
BODY = 0x76a200
WHEELS = 0x76a400
MODEL7 = 0x76a600
SHADOW = 0x76a800
NAMES = 0x76aa00
GEOM = 0x76ac00
MODEL = 0x76ae00
END = 0x76c000

DATA = {
    '_g_ghostWheelModels552E60': 0x552e60,
    '_g_ghostWheelOffsetX5533B0': 0x5533b0,
    '_g_ghostWheelOffsetZ553300': 0x553300,
    '_g_pCarNameHandles553788': 0x553788,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pRaceCarDescriptors5DB02C': 0x5db02c,
    '_g_pRaceModel7Descriptors552F70': 0x552f70,
    '_g_pRaceShadowDescriptors552F20': 0x552f20,
    '_g_pRaceWheelDescriptors552FBC': 0x552fbc,
    '_g_pRaceWheelModelGeometry563DA4': 0x563da4,
    '_g_raceObjectAngleScale': 0x47a7f0,
    '_g_raceObjectArticulatedOffset': 0x47a7e8,
    '_g_raceObjectBodyError': 0x4995a4,
    '_g_raceObjectDegrees': 0x47a7d0,
    '_g_raceObjectGroundHigh': 0x47a818,
    '_g_raceObjectGroundLow': 0x47a810,
    '_g_raceObjectNameMoveError': 0x499530,
    '_g_raceObjectNamePlaceError': 0x499508,
    '_g_raceObjectRadians': 0x47a7e0,
    '_g_raceObjectShadowError': 0x499558,
    '_g_raceObjectShadowScale': 0x47a820,
    '_g_raceObjectTenths': 0x47a7d8,
    '_g_raceObjectUpdateSuppression54F930': 0x54f930,
    '_g_raceObjectWheelError': 0x499580,
    '_g_raceObjectWorldLimit': 0x47a800,
    '_g_raceShadowGeometryScratch': 0x603710,
    '_g_raceWheelGeometryScratch': 0x5537d0,
}
CALLS = {
    '_Lisa_MoveDynamicObject': 0x446eb0,
    '_Lisa_UpdateObjectSpatialGrid': 0x446f30,
    '_Log_Printf': 0x45b5c0,
    '__ftol': FTOL,
}

CASES = [
    ('basic-car0-rotated', dict(index=0, car_type=0, flag=0, suppress=0, player_kind=1)),
    ('articulated-car7', dict(index=0, car_type=7, flag=1, suppress=0, player_kind=1)),
    ('suppressed-no-grid', dict(index=0, car_type=7, flag=0, suppress=1, player_kind=1)),
    ('remote-car1-name-move', dict(index=1, car_type=0, flag=0, suppress=0, player_kind=2, name_state=1)),
    ('shadow-clamped-oob', dict(index=0, car_type=0, flag=0, suppress=0, player_kind=1, pos_x=-100.0, pos_y=50.0, ground=10.0)),
]


class VehicleObjectsOracle:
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
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {
            0x446eb0: self._hook('move'),
            0x446f30: self._hook('update'),
            0x45b5c0: self._hook('log'),
        })
        return vm

    def observe(self, vm, original, index=0, car_type=0, flag=0, suppress=0, player_kind=1, name_state=0,
                pos_x=100.0, pos_y=50.0, pos_z=200.0, ground=20.0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x5db02c, words(BODY))
        vm.write(0x552fbc, words(WHEELS))
        vm.write(0x552f70, words(MODEL7))
        vm.write(0x552f20, words(SHADOW))
        vm.write(0x553788, words(NAMES))
        vm.write(0x563da4, words(GEOM))
        vm.write(0x54f930, words(suppress))
        vm.write(0x5537d0 + index * 0x2080, b'\x00' * 0x100)
        vm.write(0x603710 + index * 120, b'\x00' * 120)

        p_base = PLAYERS + index * 76
        vm.write(p_base + 0, words(car_type, player_kind))

        r_base = RACERS + index * 0x484c
        vm.write(r_base + 0x00, struct.pack('<ddd', pos_x, pos_y, pos_z))
        vm.write(r_base + 0xb0, struct.pack('<d', 15.0))
        vm.write(r_base + 0xf8, struct.pack('<d', 0.5))
        vm.write(r_base + 0x108, struct.pack('<d', 0.1))
        vm.write(r_base + 0x110, struct.pack('<d', 0.2))
        vm.write(r_base + 0x120, struct.pack('<d', ground))
        vm.write(r_base + 0x2fc, struct.pack('<dddd', -10.0, 10.0, 10.0, -10.0))
        vm.write(r_base + 0x31c, struct.pack('<dddd', -20.0, -20.0, 20.0, 20.0))
        vm.write(r_base + 0x558, words(flag))
        vm.write(r_base + 0x584, struct.pack('<d', 3.0))
        vm.write(r_base + 0x58c, struct.pack('<d', 4.0))

        # 1 wheel vertex per wheel for car_type
        vm.write(MODEL + 8, struct.pack('<iii', 10, 5, 20))
        for w in range(4):
            vm.write(GEOM + (car_type * 4 + w) * 8, words(1))
            vm.write(0x552e60 + (car_type * 4 + w) * 4, words(MODEL))
            vm.write(0x5533b0 + (car_type * 4 + w) * 4, words(2 + w))
            vm.write(0x553300 + (car_type * 4 + w) * 4, words(3 + w))

        vm.write(NAMES + index * 32 + 0x1c, words(name_state))

        sp = STACK
        vm.write(sp, words(STOP, index))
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

        body_d = struct.unpack('<6i', bytes(uc.mem_read(BODY + index * 32, 24)))
        sh_d = struct.unpack('<6i', bytes(uc.mem_read(SHADOW + index * 32, 24)))
        wh0 = struct.unpack('<3i', bytes(uc.mem_read(0x5537d0 + index * 0x2080 + 8, 12)))
        return dict(final=dict(body=list(body_d), shadow=list(sh_d), wheel0=list(wh0)),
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
    oracle = VehicleObjectsOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-vehicle-objects-v1', owner, owner, '_Race_UpdateVehicleObjects',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    if (shadow_x < 0.0 || shadow_x > g_raceObjectWorldLimit) shadow_x = 28000.0;',
            'shadow_x = 28000.0;',
            'shadow_x = 12345.0;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
