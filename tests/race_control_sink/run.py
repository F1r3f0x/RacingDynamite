"""Differential contract for Race_ApplyVehicleControlSink (race.c vehicle control sink)."""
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

ENTRY = 0x442030
EXTENT = 1595
BODY_HASH = 'd9e55e7e9610150e8c1cd6ea40e620d78562c5ace90fc9cef4a1dcb5af92b0bc'

HEAP = 0x760000
RACERS = 0x760000
CAMS = 0x765000
PLAYERS = 0x766000
VOICE = 0x767000
END = 0x768000

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_RaceTimer_P2': 0x552e48,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_raceControlAngleHigh': 0x47aa00,
    '_g_raceControlAngleLow': 0x47a9f0,
    '_g_raceControlAngleMiddle': 0x47a9f8,
    '_g_raceControlEnergyLimit': 0x47aa10,
    '_g_raceControlRawFirst': 0x563d58,
    '_g_raceControlRawSecond': 0x563d5c,
    '_g_raceControlSpeedLimit': 0x47aa08,
    '_g_raceControlWarningLimit': 0x47aa20,
    '_g_raceControlCache': 0x5531d0,
}
CALLS = {
    '_Audio_ResolveVoiceHandle': 0x457aa0,
    '_Race_PlaySpatialSound': 0x43e710,
    '_Race_UpdateCameraSmoothing': 0x444c20,
    '_Race_UpdateVehicleCamera': 0x442d70,
    '__ftol': FTOL,
    '_Race_UpdateVehiclePowertrain': 0x442670,
    '_Race_UpdateVehicleTransitionParent': 0x442ec0,
    '_Race_PlayAttachedBurstVoice': 0x443320,
    '_Race_SpawnPeriodicExhaustParticles': 0x444450,
    '_Race_UpdateSurfaceVoice': 0x444fa0,
    '_Race_UpdateEngineVoice': 0x4452c0,
}

CASES = [
    ('forward-cached-store', dict(first=60, second=0, steering=10, action=0, gear=1)),
    ('replay-cached-1f02', dict(first=0x1f02, second=0, steering=0, action=0, gear=1)),
    ('car8-periodic-effect', dict(first=30, second=5, steering=0, action=0, model=8, gear=1)),
    ('auto-brake-shift-down', dict(first=0, second=20, steering=0, action=0, gear=1, p12=1, speed=0.0, angle=0.0)),
    ('auto-shift-up', dict(first=80, second=0, steering=0, action=0, gear=0, p12=1, speed=50.0, angle=0.0)),
    ('action1-activate-boost', dict(first=0, second=0, steering=0, action=1, gear=1, energy=100.0, timer=-1.0, handle=42)),
    ('action1-timer-blocks-boost', dict(first=0, second=0, steering=0, action=1, gear=1, energy=100.0, timer=1.0, handle=42)),
    ('action1-low-energy-warn', dict(first=0, second=0, steering=0, action=1, gear=1, energy=50.0, timer=1.0)),
    ('action2-secondary-boost', dict(first=0, second=0, steering=0, action=2, gear=1, handle=55)),
]


class ControlSinkOracle:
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

    def _hook_arg(self, name):
        def fn(uc, addr, size, _):
            esp = uc.reg_read(UC_X86_REG_ESP)
            ret, a0 = struct.unpack('<II', uc.mem_read(esp, 8))
            self.events.append((name, a0))
            uc.reg_write(UC_X86_REG_EAX, 0)
            uc.reg_write(UC_X86_REG_EIP, ret)
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
        return fn

    def _hook_pt(self, uc, addr, size, _):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret, a0, a1 = struct.unpack('<III', uc.mem_read(esp, 12))
        self.events.append(('pt', a0, a1))
        uc.reg_write(UC_X86_REG_EAX, 0)
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def _hook_sound(self, uc, addr, size, _):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret, a0, grp, smp, a3, vol, freq, a6, sx, sz = struct.unpack('<IIIIIIIIff', uc.mem_read(esp, 40))
        self.events.append(('sound', grp, smp, vol, sx, sz))
        uc.reg_write(UC_X86_REG_EAX, 88)
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {
            0x457aa0: self._hook('resolve', VOICE),
            0x43e710: self._hook_sound,
            0x444c20: self._hook_arg('smooth'),
            0x442d70: self._hook_arg('cam'),
            0x442670: self._hook_pt,
            0x442ec0: self._hook('trans'),
            0x443320: self._hook('burst'),
            0x444450: self._hook('periodic'),
            0x444fa0: self._hook('f4fa0'),
            0x4452c0: self._hook('f52c0'),
        })
        return vm

    def observe(self, vm, original, first=60, second=0, steering=0, action=0,
                gear=1, model=0, p12=0, speed=0.0, angle=0.0, energy=0.0, timer=-1.0, handle=0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x5285c0, words(0))
        vm.write(0x552e48, struct.pack('<d', timer))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x563d54, words(CAMS))
        vm.write(0x5531d0, words(11, 22, 33, 44))
        vm.write(PLAYERS + 0, words(model, 0, 0, p12))
        vm.write(CAMS + 0x98, struct.pack('<d', speed))
        vm.write(RACERS + 0x48, struct.pack('<dd', 3.9, -4.2))
        vm.write(RACERS + 0x90, struct.pack('<d', angle))
        vm.write(RACERS + 0x27c, words(gear))
        vm.write(RACERS + 0x534, struct.pack('<d', energy))
        vm.write(RACERS + 0x544, words(handle))
        vm.write(VOICE + 0x34, words(22050))

        sp = STACK
        vm.write(sp, words(STOP, first & 0xffffffff, second & 0xffffffff, steering & 0xffffffff, action & 0xffffffff))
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

        cache = list(struct.unpack('<4I', bytes(uc.mem_read(0x5531d0, 16))))
        gear_out = struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x27c, 4)))[0]
        st_out = struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x53c, 4)))[0]
        h_out = struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x544, 4)))[0]
        cd_out = struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x548, 4)))[0]
        raw1 = struct.unpack('<I', bytes(uc.mem_read(0x563d58, 4)))[0]
        raw2 = struct.unpack('<I', bytes(uc.mem_read(0x563d5c, 4)))[0]
        vfreq = struct.unpack('<i', bytes(uc.mem_read(VOICE + 0x34, 4)))[0]
        return dict(final=dict(cache=cache, gear=gear_out, st=st_out, h=h_out, cd=cd_out, raw1=raw1, raw2=raw2, vfreq=vfreq),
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
    oracle = ControlSinkOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-control-sink-v1', owner, owner, '_Race_ApplyVehicleControlSink',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            'cache[0] = first;',
            'cache[0] = first;',
            'cache[0] = first + 1;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
