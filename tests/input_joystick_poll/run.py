"""Differential contract for Input_PollJoystickControls (input.c)."""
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

ENTRY = 0x441390
EXTENT = 3229
BODY_HASH = '22786e2e5a1de0e55f1309ee29de95039e276833364f04fd2959281c6227eb44'

PLAYERS = 0x710000
RACERS = 0x711000
SURFACE = 0x716000
END = 0x718000

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_ChampionshipCredits': 0x552f28,
    '_g_ConfirmationPromptType': 0x601674,
    '_g_CurrentCdTrackNumber': 0x552e54,
    '_g_CurrentTrackIndex': 0x552fc4,
    '_g_IsAttractDemoMode': 0x5daff0,
    '_g_IsSplitScreen': 0x55306c,
    '_g_PlayerCarChoice': 0x5530a8,
    '_g_ScreenSizeSetting': 0x527f28,
    '_g_TimeTrialActive': 0x563da0,
    '_g_cdAudioMediaPresent': 0x50ef4c,
    '_g_cdTrackCount': 0x50f070,
    '_g_gameHeight563C10': 0x563c10,
    '_g_gameMode527F6C': 0x527f6c,
    '_g_gameSavedSettings': 0x6393a0,
    '_g_gameSurfaceBuffer563DB0': 0x563db0,
    '_g_gameWidth553000': 0x553000,
    '_g_inputJoystickAngleScale': 0x47a9c8,
    '_g_inputJoystickAxisScale': 0x47a9c0,
    '_g_inputJoystickAxisX': 0x4949cc,
    '_g_inputJoystickAxisY': 0x4949d0,
    '_g_inputJoystickEarlyTime': 0x47a9e0,
    '_g_inputJoystickGearLatch': 0x49499c,
    '_g_inputJoystickNegativeSpan': 0x47a9d0,
    '_g_inputJoystickPositiveSpan': 0x47a9d8,
    '_g_inputJoystickPreviousX': 0x4949d4,
    '_g_inputJoystickPreviousY': 0x4949d8,
    '_g_inputJoystickTrackBias': 0x47a9e8,
    '_g_joystickDevices': 0x4ba9f0,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pauseMenuSelection': 0x563c04,
    '_g_raceCdTrackTable497EB8': 0x497eb8,
    '_g_raceNetworkState': 0x552f10,
    '_g_racePaused': 0x494990,
    '_g_raceResultsSelection563D68': 0x563d68,
    '_g_raceTrackStyle563CE8': 0x563ce8,
    '_g_raceTrialLimitFlag563C60': 0x563c60,
    '_g_resetWord54F988': 0x54f988,
    '_g_variable527F70': 0x527f70,
    '_g_variable5285C8': 0x5285c8,
    '_g_variable563C18': 0x563c18,
}
CALLS = {
    '_Audio_CheckCDMediaPresent': 0x457b50,
    '_Audio_InitCDTracks': 0x457da0,
    '_Audio_PlayCDTrack': 0x457ed0,
    '_Joystick_PollDevices': 0x459a20,
    '_Race_PlaySpatialSound': 0x43e710,
    '_Random_GetUnitFloat': 0x446180,
    '__ftol': FTOL,
    '_Race_ApplyVehicleControlSink': 0x442030,
    '_Race_SelectAutomaticGear': 0x444e20,
}

CASES = [
    ('steer-pos-device1', dict(device=1, ax0=50, ax1=-60, btn0=0, btn1=0)),
    ('steer-neg-device2', dict(device=2, ax0=-50, ax1=70, btn0=0, btn1=0)),
    ('steer-zero-device3-btn', dict(device=3, ax0=0, ax1=0, btn0=1, btn1=0, gear_latch=0, early_t=0.1)),
    ('steer-device3-gear-up', dict(device=3, ax0=20, ax1=0, btn0=0, btn1=1, gear_latch=0, gear=1, max_gear=5)),
    ('paused-resume', dict(paused=1, btn0=1, pause_sel=0, screen=0)),
    ('paused-nav-down', dict(paused=1, ax1=80, prev_y=0, pause_sel=0)),
    ('paused-nav-up', dict(paused=1, ax1=-80, prev_y=0, pause_sel=2)),
    ('results-select', dict(results=1, btn0=1)),
]


class JoystickPollOracle:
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
            uc.reg_write(UC_X86_REG_EIP, ret)
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
            uc.reg_write(UC_X86_REG_EAX, 0)
        return fn

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(PLAYERS, bytes(END - PLAYERS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        hooks = {va: self._hook(name) for name, va in self.calls.items() if name != '__ftol'}
        add_scoped_code_hooks(vm.uc, hooks)
        return vm

    def observe(self, vm, original, device=1, ax0=0, ax1=0, btn0=0, btn1=0,
                gear_latch=0, gear=1, max_gear=5, early_t=0.5,
                paused=0, pause_sel=0, prev_y=0, screen=0, results=0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(PLAYERS, b'\x00' * 0x1000)
        vm.write(RACERS, b'\x00' * 0x1000)
        vm.write(SURFACE, b'\x00' * 0x1000)
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x563db0, words(SURFACE))
        vm.write(0x5285c0, words(0))
        vm.write(0x494990, words(paused))
        vm.write(0x5530a8, words(results))
        vm.write(0x563c04, words(pause_sel))
        vm.write(0x527f28, words(screen))
        vm.write(0x49499c, words(gear_latch))
        vm.write(0x4949cc, words(0))
        vm.write(0x4949d0, words(0))
        vm.write(0x4949d4, words(0))
        vm.write(0x4949d8, words(prev_y))
        vm.write(0x553000, words(16))
        vm.write(0x563c10, words(16))

        # JoystickDeviceState[0]: axes at +0, buttons at +0x10?
        # Verify exact offsets via JoystickDeviceState in joystick.h (0x4ba9f0)
        vm.write(0x4ba9f0, b'\x00' * 0x88)
        vm.write(0x4ba9f0 + 0x10, struct.pack('<hh', ax0, ax1))
        vm.write(0x4ba9f0 + 0x20, bytes([btn0, btn1]))

        vm.write(PLAYERS + 8, words(device))
        vm.write(RACERS + 0x48, struct.pack('<dd', 100.0, 200.0))
        vm.write(RACERS + 0x3a4, struct.pack('<d', early_t))

        vm.write(STACK, words(STOP))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults, f'original={original} faults={faults} eip={hex(uc.reg_read(UC_X86_REG_EIP))}'
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        final = dict(
            paused=struct.unpack('<i', uc.mem_read(0x494990, 4))[0],
            pause_sel=struct.unpack('<i', uc.mem_read(0x563c04, 4))[0],
            gear_latch=struct.unpack('<i', uc.mem_read(0x49499c, 4))[0],
            prev_x=struct.unpack('<i', uc.mem_read(0x4949d4, 4))[0],
            prev_y=struct.unpack('<i', uc.mem_read(0x4949d8, 4))[0],
            r_52c=struct.unpack('<i', uc.mem_read(RACERS + 0x52c, 4))[0],
            r_5a4=struct.unpack('<i', uc.mem_read(RACERS + 0x5a4, 4))[0],
        )
        return dict(final=final, accesses=self.events)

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
    oracle = JoystickPollOracle()
    owner = 'decomp/src/input.c'
    run_contract_v2(
        'input-joystick-poll-v1', owner, owner, '_Input_PollJoystickControls',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('    g_inputJoystickPreviousY = value;\n    if (steering != 1) goto joystick_results;',
                      'g_inputJoystickPreviousY = value;',
                      'g_inputJoystickPreviousY = 0;')},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
