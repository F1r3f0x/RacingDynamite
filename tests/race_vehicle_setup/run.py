"""Differential contract for Race_SetupVehicles (race_vehicle_setup.c)."""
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

ENTRY = 0x41d190
EXTENT = 5552
BODY_HASH = '1f47030f5bb4393daeb4419e9dfef990df08187fbb7debfa180f421a418b9456'

HEAP = 0x760000
PLAYERS = 0x790000
CAR_PLC = 0x792000
CARS_MSH = 0x794000
ACT_PLC = 0x795000
ROADS = 0x796000
END = 0x798000

DATA = {
    '_g_NumRacers': 0x6192f0,
    '_g_TrackSplineCount': 0x5287f8,
    '_g_gameStateArray54F920': 0x54f920,
    '_g_ghostCarModels5DB000': 0x5db000,
    '_g_ghostWheelModels552E60': 0x552e60,
    '_g_ghostWheelOffsetX5533B0': 0x5533b0,
    '_g_ghostWheelOffsetZ553300': 0x553300,
    '_g_pActivePLC': 0x54f9cc,
    '_g_pCarsMSH': 0x527f34,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pRaceWheelModelGeometry563DA4': 0x563da4,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_raceFallbackOrder': 0x4972b0,
    '_g_raceFirstPositionX5530BC': 0x5530bc,
    '_g_raceFirstPositionY5530C0': 0x5530c0,
    '_g_raceFirstPositionZ5530C4': 0x5530c4,
    '_g_racePowertrainParameters': 0x492568,
    '_g_raceProjectionHeight552F5C': 0x552f5c,
    '_g_raceProjectionWidth552D80': 0x552d80,
    '_g_raceSetupAngleScale': 0x4798a8,
    '_g_raceSetupBoundsScale': 0x479940,
    '_g_raceSetupCameraBoundsScale': 0x479948,
    '_g_raceSetupDegrees': 0x479900,
    '_g_raceSetupFrontScale': 0x479928,
    '_g_raceSetupGridDistance': 0x479898,
    '_g_raceSetupHalfPi': 0x479890,
    '_g_raceSetupMissingCar': 0x498fcc,
    '_g_raceSetupMissingWheel': 0x498fe4,
    '_g_raceSetupModelMass': 0x4923b8,
    '_g_raceSetupProjection': 0x527f80,
    '_g_raceSetupRearScale': 0x479930,
    '_g_raceSetupSectionScale': 0x4798f8,
    '_g_raceSetupWheelMemory': 0x499008,
    '_g_raceSetupWorldScale': 0x479920,
    '_g_raceShadowGeometryScratch': 0x603710,
    '_g_raceTorqueCurves': 0x54f9f0,
    '_g_raceWheelGeometryScratch': 0x5537d0,
    '_g_trackCarsPlacements': 0x552fc8,
    '_g_variable494980': 0x494980,
    '_g_variable55307C': 0x55307c,
}
CALLS = {
    '_Log_Printf': 0x45b5c0,
    '_Math_NormalizeAngleRadians': 0x446330,
    '_Mem_Calloc': 0x45afb0,
    '_Mem_FatalOutOfMemory': 0x446560,
    '__ftol': FTOL,
    '_exit': 0x4697e0,
    '_Race_BuildTorqueCurve': 0x411dc0,
    '_Race_SetupAiOpponents': 0x4196a0,
}

CASES = [
    ('single-racer-ok', dict(racers=1, scale_y=0)),
    ('two-racers-scale-y', dict(racers=2, scale_y=1)),
    ('missing-car-0', dict(racers=1, missing_car=True)),
    ('missing-wheel-0', dict(racers=1, missing_wheel=True)),
    ('wheel-overflow', dict(racers=1, wheel_overflow=True)),
]


class VehicleSetupOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def _alloc(self, size):
        size = max(16, (size + 15) & ~15)
        ptr = self.heap_ptr
        self.heap_ptr += size
        return ptr

    def _hook(self, name):
        def fn(uc, addr, size, _):
            esp = uc.reg_read(UC_X86_REG_ESP)
            ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
            if name == '_Mem_Calloc':
                _, sz = struct.unpack('<II', uc.mem_read(esp + 4, 8))
                ptr = self._alloc(sz)
                self.events.append(f'calloc:{sz}')
                uc.reg_write(UC_X86_REG_EAX, ptr)
            elif name == '_Mem_FatalOutOfMemory':
                self.events.append('oom')
                self.exit_code = 99
                uc.emu_stop()
                return
            elif name == '_Log_Printf':
                self.events.append('log')
                uc.reg_write(UC_X86_REG_EAX, 0)
            elif name == '_exit':
                code = struct.unpack('<i', uc.mem_read(esp + 4, 4))[0]
                self.events.append(f'exit:{code}')
                self.exit_code = code
                uc.emu_stop()
                return
            elif name == '_Math_NormalizeAngleRadians':
                ang = struct.unpack('<d', uc.mem_read(esp + 4, 8))[0]
                # Push ang back in ST(0) via tiny return? Better: don't hook real Math_NormalizeAngleRadians!
                return
            elif name == '_Race_BuildTorqueCurve':
                self.events.append('torque')
                uc.reg_write(UC_X86_REG_EAX, 0)
            elif name == '_Race_SetupAiOpponents':
                self.events.append('ai_setup')
                uc.reg_write(UC_X86_REG_EAX, 0)
            uc.reg_write(UC_X86_REG_EIP, ret)
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
        return fn

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        hooks = {va: self._hook(name) for name, va in self.calls.items()
                 if name not in ('__ftol', '_Math_NormalizeAngleRadians')}
        add_scoped_code_hooks(vm.uc, hooks)
        return vm

    def observe(self, vm, original, racers=1, scale_y=0,
                missing_car=False, missing_wheel=False, wheel_overflow=False):
        vm.reset()
        uc = vm.uc
        self.events = []
        self.heap_ptr = HEAP
        self.exit_code = None
        vm.write(HEAP, b'\x00' * (PLAYERS - HEAP))
        vm.write(PLAYERS, b'\x00' * 0x1000)
        vm.write(CAR_PLC, b'\x00' * 0x1000)
        vm.write(CARS_MSH, b'\x00' * 0x1000)
        vm.write(ACT_PLC, b'\x00' * 0x100)
        vm.write(ROADS, b'\x00' * 0x100)

        vm.write(0x6192f0, words(racers))
        vm.write(0x5287f8, words(10))
        vm.write(0x54f920, words(scale_y))
        vm.write(0x494980, words(0))
        vm.write(0x55307c, words(1))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x552fc8, words(CAR_PLC))
        vm.write(0x527f34, words(CARS_MSH))
        vm.write(0x54f9cc, words(ACT_PLC))
        vm.write(0x552f60, words(ROADS))
        vm.write(0x552d80, words(64))
        vm.write(0x552f5c, words(48))

        # Shared 1-vertex mesh at offset 0 (and optional overflowing mesh at offset 64 bytes = index 16)
        vm.write(CARS_MSH, struct.pack('<5i', 1, 0, 10, 20, 30))
        vm.write(CARS_MSH + 64, struct.pack('<5i', 200, 0, 10, 20, 30))

        # Build 11 models * (1 body + 4 wheels) = 55 PLC entries
        entries = []
        for m in range(11):
            tag = m * 10
            if not (missing_car and m == 0):
                entries.append((0, tag, 0, 0, 0))
            for w in range(4):
                if missing_wheel and m == 0 and w == 0:
                    continue
                off = 16 if (wheel_overflow and m == 0 and w == 0) else 0
                entries.append((off, tag + 1 + w, (w + 1) * 10, 0, (w + 1) * 5))
        plc_buf = struct.pack('<i', len(entries))
        for off, tag, x, y, z in entries:
            plc_buf += struct.pack('<5i', off, tag, x, y, z)
        vm.write(CAR_PLC, plc_buf)
        vm.write(ACT_PLC, struct.pack('<6i', 0, 0, 0, 100, 50, 200))
        vm.write(ROADS, struct.pack('<id', 0, 1.0))

        vm.write(STACK, words(STOP))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        if self.exit_code is None:
            assert not faults, f'original={original} faults={faults} eip={hex(uc.reg_read(UC_X86_REG_EIP))}'
            assert uc.reg_read(UC_X86_REG_EIP) == STOP
            assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        live = struct.unpack('<i', bytes(uc.mem_read(0x494980, 4)))[0]
        fx = struct.unpack('<i', bytes(uc.mem_read(0x5530bc, 4)))[0]
        fy = struct.unpack('<i', bytes(uc.mem_read(0x5530c0, 4)))[0]
        fz = struct.unpack('<i', bytes(uc.mem_read(0x5530c4, 4)))[0]
        return dict(final=dict(live=live, fx=fx, fy=fy, fz=fz, exit_code=self.exit_code),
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
    oracle = VehicleSetupOracle()
    owner = 'decomp/src/race_vehicle_setup.c'
    run_contract_v2(
        'race-vehicle-setup-v1', owner, owner, '_Race_SetupVehicles',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('    g_variable494980=(int32_t)((uint32_t)g_variable494980+(uint32_t)g_NumRacers*0x30u);',
                      '*0x30u);', '*0x31u);')},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
