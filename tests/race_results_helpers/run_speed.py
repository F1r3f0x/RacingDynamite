"""Differential contract for Race_DrawSpeedometer (speedometer dial & readout)."""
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

ENTRY = 0x440840
EXTENT = 1101
BODY_HASH = '803d05cbbb06cf0654c5e8c81f191e344a7ab112671e593d45ee4eb619e03b3f'
RACERS = 0x710000
PLAYERS = 0x718000
CAMS = 0x719000
CFGS = 0x71a000
HUD = 0x71b000
SPEEDO = 0x71b100
CMD = 0x71c000
PKT = 0x71c100
END = 0x71d000
DATA = {
    '_g_ActiveFontColor': 0x54f9d4,
    '_g_SpeedoPosition': 0x553770,
    '_g_gameSurfaceBuffer563DB0': 0x563db0,
    '_g_lisaDrawCommands': 0x63c5bc,
    '_g_lisaRasterPacketStorage': 0x63c600,
    '_g_menuRasterContext': 0x498730,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pShadeTable5DFE64': 0x5dfe64,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_pVehicleConfigs': 0x5daff4,
    '_g_raceHudAssetHandles': 0x5285e0,
    '_g_raceHudCoordinateTable': 0x553780,
    '_g_racePaused': 0x494990,
    '_g_speedDisplayFormat': 0x49973c,
    '_g_speedDisplayScale': 0x47a9b0,
    '_g_speedFirstAngle': 0x47a998,
    '_g_speedJitterChance': 0x47a968,
    '_g_speedJitterMinus': 0x47a978,
    '_g_speedJitterPlus': 0x47a970,
    '_g_speedMaximumAngle': 0x47a990,
    '_g_speedRadians': 0x47a9a0,
    '_g_speedSecondAngle': 0x47a9a8,
    '_g_speedSmoothing': 0x47a988,
    '_g_speedTargetScale': 0x47a980,
}
CALLS = {
    '_Font_DrawText': 0x456660,
    '_Gfx_DrawDispatch': 0x456d20,
    '_Race_ExecuteRasterCommands': 0x438030,
    '_Random_GetUnitFloat': 0x446180,
    '__ftol': FTOL,
    '_sprintf': 0x4695c0,
}


class SpeedoOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)

    def _ret(self, uc):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)
        return esp

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(RACERS, bytes(END - RACERS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        def on_raster(uc, pc, size, data):
            esp = self._ret(uc)
            ctx = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
            self.events.append(('raster', bytes(uc.mem_read(ctx, 32)).hex(),
                                bytes(uc.mem_read(PKT, 48)).hex()))
        def on_sprite(uc, pc, size, data):
            esp = self._ret(uc)
            hdl, pptr, fl = struct.unpack('<III', uc.mem_read(esp + 4, 12))
            px, py = struct.unpack('<ii', uc.mem_read(pptr, 8))
            self.events.append(('sprite', hdl, px, py, fl))
        def on_text(uc, pc, size, data):
            esp = self._ret(uc)
            tp, f, x, y = struct.unpack('<Iiii', uc.mem_read(esp + 4, 16))
            txt = bytes(uc.mem_read(tp, 16)).split(b'\0', 1)[0].decode('latin1')
            self.events.append(('text', txt, f, x, y))
        add_scoped_code_hooks(vm.uc, {
            0x438030: on_raster,
            0x456d20: on_sprite,
            0x456660: on_text,
        })
        return vm

    def observe(self, vm, original, *, jitter=0.0, paused=0, seed=1, raw_speed=50.0,
                cur_angle=10.0, cam_speed=25.0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x563d54, words(CAMS))
        vm.write(0x5daff4, words(CFGS))
        vm.write(0x553780, words(HUD))
        vm.write(0x553770, words(SPEEDO))
        vm.write(0x63c5bc, words(CMD))
        vm.write(0x63c600, words(PKT))
        vm.write(0x494990, words(paused))
        vm.write(0x54f9d4, words(0))
        vm.write(0x4bb08c, words(seed))
        vm.write(0x5dfe64, words(0x71d000))
        vm.write(0x5285e0, struct.pack('<32I', *range(100, 132)))
        vm.write(RACERS, bytes(18508))
        vm.write(PLAYERS, bytes(76))
        vm.write(CAMS, bytes(464))
        vm.write(CFGS, bytes(200))
        vm.write(HUD, struct.pack('<16i', 0, 0, 0, 0, 0, 10, 20, 15, 25, 40, 50, 20, 5, 0, 0, 0))
        vm.write(SPEEDO, struct.pack('<16i', 0, 0, 0, 0, 0, 0, 30, 40, 0, 0, 0, 0, 0, 0, 0, 0))
        vm.write(CMD, bytes(32))
        vm.write(PKT, bytes(64))
        vm.write(PLAYERS + 0x2c, struct.pack('<4i', 0, 0, 320, 200))
        vm.write(CFGS + 0x38, struct.pack('<d', jitter))
        vm.write(RACERS + 0x288, struct.pack('<d', raw_speed))
        vm.write(RACERS + 0x290, struct.pack('<d', cur_angle))
        vm.write(CAMS + 0x98, struct.pack('<d', cam_speed))
        vm.write(STACK, words(STOP, 0))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(
            final=dict(
                angle=uc.mem_read(RACERS + 0x290, 8).hex(),
                ctx=uc.mem_read(0x498730, 32).hex(),
                pkt=uc.mem_read(PKT, 48).hex(),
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
    yield 'static-normal', dict()
    yield 'clamp-270', dict(raw_speed=200.0, cur_angle=260.0)
    yield 'jitter-paused', dict(jitter=100.0, paused=1)
    yield 'jitter-plus', dict(jitter=100.0, seed=1)
    yield 'jitter-minus', dict(jitter=100.0, seed=30000)
    yield 'neg-speed-abs', dict(cam_speed=-42.5)


if __name__ == '__main__':
    oracle = SpeedoOracle()
    owner = 'decomp/src/race_results_helpers.c'
    run_contract_v2(
        'results-speedo-v1', owner, owner, '_Race_DrawSpeedometer',
        Path(__file__).with_name('caller_speed.c'), oracle,
        {'negative': ('*(double *)(racer + 0x290) = angle;', '= angle;', '= angle + 1.0;')},
        emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
        targets=CALLS, check_linked_hook=linked_body,
    )
