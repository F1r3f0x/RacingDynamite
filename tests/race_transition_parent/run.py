"""Differential contract for Race_UpdateVehicleTransitionParent (race.c vehicle transition parent)."""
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

ENTRY = 0x442ec0
EXTENT = 1119
BODY_HASH = '8c1836896a34a853e056b2867982ba48b4af1fe35c2d180da1508c0ea155d779'

HEAP = 0x760000
RACERS = 0x760000
CAMS = 0x76a000
PLAYERS = 0x76b000
VOICE = 0x76c000
END = 0x76d000

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_IsSplitScreen': 0x55306c,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_raceTransitionCameraFloor': 0x47aaf0,
    '_g_raceTransitionCameraLimit': 0x47aae0,
    '_g_raceTransitionCameraScale': 0x47aae8,
    '_g_raceTransitionDecay': 0x47aad0,
    '_g_raceTransitionEnergyLimit': 0x47ab08,
    '_g_raceTransitionForwardScale': 0x47aaf8,
    '_g_raceTransitionLateralScale': 0x47ab00,
    '_g_raceTransitionModelForces': 0x4923e8,
    '_g_raceTransitionRecovery': 0x492508,
}
CALLS = {
    '_Audio_ResolveVoiceHandle': 0x457aa0,
    '_Race_PlaySpatialSound': 0x43e710,
    '__ftol': FTOL,
    '_Race_PlayAttachedBurstVoice': 0x443320,
    '_Race_UpdateVehicleTransition': 0x443640,
}

CASES = [
    ('recover-under-limit', dict(state=0, energy=50.0, model=0)),
    ('recover-over-limit-p0', dict(state=0, energy=105.0, model=0, index=0)),
    ('recover-over-limit-p1-split', dict(state=0, energy=105.0, model=2, index=1, split=1)),
    ('state1-human-decay', dict(state=1, energy=20.0, model=3, speed=10.0, ai=0)),
    ('state1-ai-exhaust', dict(state=1, energy=1.0, model=3, speed=30.0, ai=1)),
    ('state2-lateral-burst', dict(state=2, energy=40.0, model=0, speed=5.0, yaw=0.7)),
    ('pending-trigger-sound', dict(state=1, energy=30.0, trigger=1, handle=77)),
]


class TransitionParentOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def _hook_void(self, name):
        def fn(uc, addr, size, _):
            esp = uc.reg_read(UC_X86_REG_ESP)
            ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
            self.events.append(name)
            uc.reg_write(UC_X86_REG_EAX, 0)
            uc.reg_write(UC_X86_REG_EIP, ret)
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
        return fn

    def _hook_resolve(self, uc, addr, size, _):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret, h = struct.unpack('<II', uc.mem_read(esp, 8))
        self.events.append(('resolve', h))
        uc.reg_write(UC_X86_REG_EAX, VOICE)
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def _hook_sound(self, uc, addr, size, _):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret, a0, grp, smp, a3, vol, freq, a6, sx, sz = struct.unpack('<IIIIIIIIff', uc.mem_read(esp, 40))
        self.events.append(('sound', grp, smp, vol, sx, sz))
        uc.reg_write(UC_X86_REG_EAX, 99)
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {
            0x457aa0: self._hook_resolve,
            0x43e710: self._hook_sound,
            0x443320: self._hook_void('burst'),
            0x443640: self._hook_void('after'),
        })
        return vm

    def observe(self, vm, original, state=0, energy=50.0, model=0, index=0, split=0,
                speed=0.0, ai=0, yaw=0.0, trigger=0, handle=0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x5285c0, words(index))
        vm.write(0x55306c, words(split))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x563d54, words(CAMS))
        vm.write(0x552ffc, words(PLAYERS))
        r = RACERS + index * 0x484c
        c = CAMS + index * 0x1d0
        p = PLAYERS + index * 76
        vm.write(r + 0x48, struct.pack('<dd', 12.7, -8.3))
        vm.write(r + 0xf8, struct.pack('<d', yaw))
        vm.write(r + 0x534, struct.pack('<d', energy))
        vm.write(r + 0x53c, words(state))
        vm.write(r + 0x544, words(handle))
        vm.write(r + 0x54c, words(1))
        vm.write(r + 0x550, words(trigger))
        vm.write(c + 0x78, struct.pack('<dd', 1.0, 2.0))
        vm.write(c + 0x98, struct.pack('<d', speed))
        vm.write(c + 0xd8, struct.pack('<d', 100.0))
        vm.write(p + 0, words(model, ai))
        vm.write(VOICE + 0x34, words(22050))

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

        e_out = struct.unpack('<d', bytes(uc.mem_read(r + 0x534, 8)))[0]
        st_out = struct.unpack('<i', bytes(uc.mem_read(r + 0x53c, 4)))[0]
        h_out = struct.unpack('<i', bytes(uc.mem_read(r + 0x544, 4)))[0]
        f_out = struct.unpack('<i', bytes(uc.mem_read(r + 0x54c, 4)))[0]
        tr_out = struct.unpack('<i', bytes(uc.mem_read(r + 0x550, 4)))[0]
        cx, cz = struct.unpack('<dd', bytes(uc.mem_read(c + 0x78, 16)))
        cd8 = struct.unpack('<d', bytes(uc.mem_read(c + 0xd8, 8)))[0]
        vfreq = struct.unpack('<i', bytes(uc.mem_read(VOICE + 0x34, 4)))[0]
        return dict(final=dict(e=e_out, st=st_out, h=h_out, f=f_out, tr=tr_out, cx=cx, cz=cz, cd8=cd8, vfreq=vfreq),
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
    oracle = TransitionParentOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-transition-parent-v1', owner, owner, '_Race_UpdateVehicleTransitionParent',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '*(volatile double *)(racer + 0x534u) = value + *(const volatile double *)(racer + 0x534u);',
            'value +',
            'value -',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
