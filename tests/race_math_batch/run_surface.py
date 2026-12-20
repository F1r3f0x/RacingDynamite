"""Differential contract for Race_UpdateSurfaceVoice (surface voice updater)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x444fa0
EXTENT = 790
BODY_HASH = '14aba9071001f31b50713e864dfddd7431ee1a305f724cfbe902dffd26bd5131'
CIFMOD = 0x46991a
RESOLVE = 0x457aa0
RACERS = 0x710000
VOICES = 0x720000
END = 0x722000
RATES = 0x4974d0
CAMERAS = 0x498538
DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_CinematicCameraAngleState': 0x563d20,
    '_g_CurrentTrackIndex': 0x552fc4,
    '_g_IsSplitScreen': 0x55306c,
    '_g_RaceTimer': 0x54f980,
    '_g_SplitScreenMode': 0x552f58,
    '_g_TrackFlybyCameras': CAMERAS,
    '_g_leaderVehicle4949A4': 0x4949a4,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_raceSurfaceVoiceAttenuationScale': 0x47aca0,
    '_g_raceSurfaceVoiceCinematicTime': 0x47ac88,
    '_g_raceSurfaceVoiceDistanceScale': 0x47ac90,
    '_g_raceSurfaceVoicePitchScale': 0x47acb0,
    '_g_raceSurfaceVoiceRadius': 0x47ac98,
    '_g_raceSurfaceVoiceRates': RATES,
    '_g_raceSurfaceVoiceSelectorPeriod': 0x47aca8,
    '_g_raceSurfaceVoiceVolumeScale': 0x47acb8,
}
CALLS = {'__ftol': FTOL, '__CIfmod': CIFMOD, '_Audio_ResolveVoiceHandle': RESOLVE}


class SurfaceVoiceOracle:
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
        add_scoped_code_hooks(vm.uc, {RESOLVE: self.on_resolve})
        return vm

    def on_resolve(self, uc, pc, size, data):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
        handle = struct.unpack('<i', uc.mem_read(esp + 4, 4))[0]
        self.calls.append(handle)
        ptr = 0 if handle <= 0 else VOICES + (handle - 1) * 36
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)
        from unicorn.x86_const import UC_X86_REG_EAX
        uc.reg_write(UC_X86_REG_EAX, ptr)

    def observe(self, vm, original, *, mute=0, active=0, leader=1, split=0, split_mode=0,
                timer=10.0, cam=0, track=0, finish0=0, finish1=0, cam_block=0,
                pos=(0.0, 0.0), lpos=(0.0, 0.0), speed=2.0, surf=0,
                h0=1, h1=2, s_x=0.0):
        vm.reset()
        uc = vm.uc
        self.calls = []
        vm.write(0x5285c0, words(active))
        vm.write(0x4949a4, words(leader))
        vm.write(0x55306c, words(split))
        vm.write(0x552f58, words(split_mode))
        vm.write(0x552fc4, words(track))
        vm.write(0x563d20, words(cam))
        vm.write(0x54f980, struct.pack('<d', timer))
        vm.write(0x5daffc, words(RACERS))
        vm.write(RATES, struct.pack('<9i', 2000, 2100, 2200, 2300, 2400, 2500, 2600, 2700, 2800))
        vm.write(CAMERAS, struct.pack('<5f', 100.0, 0.0, 50.0, 0.0, 0.0))
        vm.write(RACERS, bytes(18508 * 2))
        vm.write(VOICES, b'\x55' * 72)

        r = RACERS + active * 18508
        l = RACERS + leader * 18508
        vm.write(r + 0x354, words(mute & 1))
        vm.write(r + 0x358, words((mute >> 1) & 1))
        vm.write(r + 0x35c, words((mute >> 2) & 1))
        vm.write(r + 0x270, words((mute >> 3) & 1))
        vm.write(RACERS + 0x528, words(finish0))
        vm.write(RACERS + 0x4d74, words(finish1))
        vm.write(RACERS + 0x604, words(cam_block))
        vm.write(RACERS + 0x484c, struct.pack('<d', s_x))
        vm.write(r + 0x00, struct.pack('<d', pos[0]))
        vm.write(r + 0x10, struct.pack('<d', pos[1]))
        vm.write(l + 0x00, struct.pack('<d', lpos[0]))
        vm.write(l + 0x10, struct.pack('<d', lpos[1]))
        vm.write(r + 0x118, struct.pack('<d', speed))
        vm.write(r + 0x158, words(surf))
        vm.write(r + 0x978, words(h0, h1))

        vm.write(STACK, words(STOP, 0xbadf00d))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(
            final=dict(voices=digest(uc.mem_read(VOICES, 72))),
            accesses=self.calls,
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
    for bit in (1, 2, 4, 8):
        yield f'mute-{bit}', dict(mute=bit)
    yield 'active-zero-dist', dict()
    yield 'active-dist-50', dict(pos=(50.0, 0.0), lpos=(0.0, 0.0))
    yield 'active-dist-far', dict(pos=(5000.0, 0.0), lpos=(0.0, 0.0))
    yield 'selector-1', dict(surf=1)
    yield 'selector-9-wrap-4', dict(surf=9)
    yield 'selector-11', dict(surf=11)
    yield 'high-volume-clamp', dict(speed=1000.0)
    yield 'negative-speed', dict(speed=-2.0)
    yield 'null-voice-0', dict(h0=0, h1=2)
    yield 'null-voices', dict(h0=0, h1=0)
    yield 'cinematic-active', dict(timer=120.0, finish0=1, cam=0, pos=(10.0, 20.0))
    yield 'cinematic-cam3-blocked', dict(timer=120.0, finish0=1, cam=3, pos=(10.0, 20.0))
    yield 'cinematic-flag-blocked', dict(timer=120.0, finish0=1, cam_block=1, pos=(10.0, 20.0))
    yield 'cinematic-split', dict(timer=150.0, split=1, finish0=1, finish1=1, pos=(10.0, 20.0))
    yield 'split-second-listener', dict(split=1, split_mode=0, pos=(1000.0, 0.0), lpos=(0.0, 0.0), s_x=990.0)
    yield 'split-second-zero', dict(split=1, split_mode=0, pos=(1000.0, 0.0), lpos=(0.0, 0.0), s_x=1000.0)
    yield 'vehicle-1', dict(active=1, leader=0, pos=(20.0, 30.0), lpos=(5.0, 10.0))


if __name__ == '__main__':
    oracle = SurfaceVoiceOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'surface-voice-v1', owner, owner, '_Race_UpdateSurfaceVoice',
        Path(__file__).with_name('caller_surface.c'), oracle,
        {'negative': ('voice->frequency = 1000;', '1000', '999')},
        emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
        targets=CALLS, check_linked_hook=linked_body,
    )
