"""Differential contract for Race_UpdateEngineVoice (engine and optional ghost voice update)."""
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
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x4452c0
EXTENT = 1649
BODY_HASH = 'e619775a5484e801ec78360c4dceced0211ecb6fbf2304ed5b21a76c01662fc8'
RESOLVE = 0x457aa0
RACERS = 0x710000
GHOST = 0x71c000
VOICES = 0x720000
END = 0x722000
CAMERAS = 0x498538
DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_CinematicCameraAngleState': 0x563d20,
    '_g_CurrentTrackIndex': 0x552fc4,
    '_g_IsSplitScreen': 0x55306c,
    '_g_RaceTimer': 0x54f980,
    '_g_SplitScreenMode': 0x552f58,
    '_g_TrackFlybyCameras': CAMERAS,
    '_g_gameMode527F6C': 0x527f6c,
    '_g_ghostDescriptors525E40': 0x525e40,
    '_g_leaderVehicle4949A4': 0x4949a4,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_raceEngineVoiceAttenuationScale': 0x47ace0,
    '_g_raceEngineVoiceCinematicTime': 0x47acc0,
    '_g_raceEngineVoiceDistanceScale': 0x47acd0,
    '_g_raceEngineVoiceGhostVolumeScale': 0x47acf8,
    '_g_raceEngineVoiceRadius': 0x47acd8,
    '_g_raceEngineVoiceVolumeScale': 0x47acf0,
    '_g_raceOptionalVoice603AD8': 0x603ad8,
    '_g_raceOrderingModeFlag553068': 0x553068,
}
CALLS = {'__ftol': FTOL, '_Audio_ResolveVoiceHandle': RESOLVE}


class EngineVoiceOracle:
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
        ptr = 0 if handle <= 0 or handle > 3 else VOICES + (handle - 1) * 36
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)
        uc.reg_write(UC_X86_REG_EAX, ptr)

    def observe(self, vm, original, *, mute=0, active=0, leader=1, split=0, split_mode=0,
                timer=10.0, cam=0, track=0, finish0=0, finish1=0, cam_block=0,
                pos=(0.0, 0.0), lpos=(0.0, 0.0), rpm=10.0, h0=1, h1=2, h_opt=3,
                order_flag=0, game_mode=0, s_x=0.0, gpos=(10, 20)):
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
        vm.write(0x525e40, words(GHOST))
        vm.write(0x553068, words(order_flag))
        vm.write(0x527f6c, words(game_mode))
        vm.write(0x603ad8, words(h_opt))
        vm.write(CAMERAS, struct.pack('<5f', 100.0, 0.0, 50.0, 0.0, 0.0))
        vm.write(RACERS, bytes(18508 * 2))
        vm.write(GHOST, struct.pack('<4i', 0, gpos[0], 0, gpos[1]))
        vm.write(VOICES, b'\x55' * 108)

        r = RACERS + active * 18508
        l = RACERS + leader * 18508
        vm.write(r + 0x354, words(mute & 1))
        vm.write(r + 0x358, words((mute >> 1) & 1))
        vm.write(r + 0x35c, words((mute >> 2) & 1))
        vm.write(RACERS + 0x528, words(finish0))
        vm.write(RACERS + 0x4d74, words(finish1))
        vm.write(RACERS + 0x604, words(cam_block))
        vm.write(RACERS + 0x484c, struct.pack('<d', s_x))
        vm.write(r + 0x00, struct.pack('<d', pos[0]))
        vm.write(r + 0x10, struct.pack('<d', pos[1]))
        vm.write(l + 0x00, struct.pack('<d', lpos[0]))
        vm.write(l + 0x10, struct.pack('<d', lpos[1]))
        vm.write(r + 0x288, struct.pack('<d', rpm))
        vm.write(r + 0x650, words(h0, h1))
        idx = max(1, min(199, int(rpm) * 2))
        vm.write(r + 0x658 + idx, bytes([5]))
        vm.write(r + 0x71f + idx, bytes([40]))
        vm.write(r + 0x7e8 + idx, bytes([2]))
        vm.write(r + 0x8af + idx, bytes([30]))

        vm.write(STACK, words(STOP, 0xbadf00d))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(
            final=dict(voices=digest(uc.mem_read(VOICES, 108))),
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
    yield 'mute-1', dict(mute=1)
    yield 'mute-2', dict(mute=2)
    yield 'mute-4', dict(mute=4)
    yield 'active-zero-dist', dict()
    yield 'active-dist-50', dict(pos=(50.0, 0.0), lpos=(0.0, 0.0))
    yield 'active-dist-far', dict(pos=(5000.0, 0.0), lpos=(0.0, 0.0))
    yield 'rpm-clamp-low', dict(rpm=0.0)
    yield 'rpm-clamp-high', dict(rpm=200.0)
    yield 'null-voices', dict(h0=0, h1=0)
    yield 'cinematic-active', dict(timer=120.0, finish0=1, cam=0, pos=(10.0, 20.0))
    yield 'split-second-listener', dict(split=1, split_mode=0, pos=(1000.0, 0.0), lpos=(0.0, 0.0), s_x=990.0)
    yield 'optional-ghost-follow', dict(order_flag=1, game_mode=2, gpos=(30, 40))
    yield 'optional-ghost-cinematic', dict(order_flag=1, game_mode=2, timer=120.0, finish0=1, gpos=(30, 40))
    yield 'optional-ghost-muted', dict(order_flag=1, game_mode=2, mute=1)
    yield 'optional-ghost-split', dict(order_flag=1, game_mode=2, split=1, gpos=(100, 20), s_x=95.0)


if __name__ == '__main__':
    oracle = EngineVoiceOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-engine-voice-v1', owner, owner, '_Race_UpdateEngineVoice',
        Path(__file__).with_name('caller_engine.c'), oracle,
        {'negative': ('if (index > 199) index = 199;', '199) index = 199', '199) index = 198')},
        emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
        targets=CALLS, check_linked_hook=linked_body,
    )
