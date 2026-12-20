"""Differential contract for Race_UpdateWeatherGeometry (race.c weather mesh/particle/voice update)."""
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

ENTRY = 0x434840
EXTENT = 2818
BODY_HASH = '0cb03adc22e84ce2eefebe4d4cad242bb5ba0a0401079fde3fee9db702a5689f'

HEAP = 0x760000
RACERS = 0x760000
RAIN = 0x76a000
SNOW = 0x76b000
DESCS = 0x76c000
COL = 0x76d000
VOICE = 0x76e000
ROAD = 0x76e200
PLC = 0x76e400
END = 0x76f000

DATA = {
    '_g_IsSplitScreen': 0x55306c,
    '_g_RaceTimer': 0x54f980,
    '_g_TrackSplineCount': 0x5287f8,
    '_g_WeatherActive': 0x552f30,
    '_g_WeatherType': 0x553774,
    '_g_WeatherViewportCount': 0x54f98c,
    '_g_leaderVehicle4949A4': 0x4949a4,
    '_g_pActivePLC': 0x54f9cc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pRainMesh_P2': 0x563c34,
    '_g_pTrackCOL': 0x54f900,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_raceOrderingElapsedTime5285D8': 0x5285d8,
    '_g_raceParticleErrors': 0x4993b4,
    '_g_raceParticleScratch': 0x639330,
    '_g_raceProjectionHeight552F5C': 0x552f5c,
    '_g_raceProjectionWidth552D80': 0x552d80,
    '_g_raceSetting553084': 0x553084,
    '_g_raceTrackShading527F74': 0x527f74,
    '_g_raceWeatherCellHeight': 0x47a4a8,
    '_g_raceWeatherCellScale': 0x47a4b0,
    '_g_raceWeatherFadeHalf': 0x47a468,
    '_g_raceWeatherFadeScale': 0x47a460,
    '_g_raceWeatherFinishDelay': 0x47a448,
    '_g_raceWeatherFixedScale': 0x47a4d0,
    '_g_raceWeatherHorizontalRange': 0x47a470,
    '_g_raceWeatherLimit': 0x47a458,
    '_g_raceWeatherPhaseStep': 0x47a480,
    '_g_raceWeatherPhaseTurn': 0x47a488,
    '_g_raceWeatherRoadRange': 0x47a4c8,
    '_g_raceWeatherSwayRange': 0x47a490,
    '_g_raceWeatherVelocityBias': 0x47a4a0,
    '_g_raceWeatherVelocityScale': 0x47a498,
    '_g_raceWeatherVerticalRange': 0x47a478,
    '_g_raceWeatherVolumeFixed': 0x47a4c0,
    '_g_raceWeatherVolumeScale': 0x47a4b8,
    '_g_weatherDescriptors553030': 0x553030,
    '_g_weatherMesh563C30': 0x563c30,
    '_g_weatherTick563CF4': 0x563cf4,
    '_g_weatherVoices525E50': 0x525e50,
    '_g_weatherWords525E30': 0x525e30,
    '_g_weatherWords563D28': 0x563d28,
    '_g_weatherWords563D38': 0x563d38,
}
CALLS = {
    '_Audio_ResolveVoiceHandle': 0x457aa0,
    '_Gfx_SetPaletteNative': 0x456c40,
    '_Lisa_UpdateObjectSpatialGrid': 0x446f30,
    '_Log_Printf': 0x45b5c0,
    '_Race_FadePalette': 0x445f20,
    '_Race_PlaySpatialSound': 0x43e710,
    '_Random_GetUnitFloat': 0x446180,
    '__ftol': FTOL,
    '_Race_PublishSceneryParticle': 0x434380,
}

CASES = [
    ('clear-weather-idle', dict(wtype=0, vp=1)),
    ('rain-finish-clear-meshes', dict(wtype=1, vp=1, finish=1, timer=200.0, r_pairs=4, s_pairs=2)),
    ('rain-add-drop-and-grid', dict(wtype=1, vp=1, active=1, timer=-1.0, elapsed=10.0, tick=0, r_verts=0, r_pairs=0)),
    ('rain-remove-drop', dict(wtype=1, vp=1, active=0, timer=-1.0, elapsed=10.0, tick=0, r_verts=4, r_pairs=2)),
    ('snow-add-and-sway', dict(wtype=2, vp=1, active=1, timer=-1.0, elapsed=10.0, tick=0, s_verts=0, s_pairs=0, phase=6.2)),
    ('snow-move-existing', dict(wtype=2, vp=1, active=1, timer=10.0, elapsed=1.0, tick=0, s_verts=2, s_pairs=2, phase=0.5, speed=15.0)),
    ('voice-ramp-up-type3', dict(wtype=3, vp=1, active=1, vol=10000)),
    ('voice-ramp-down-type3', dict(wtype=3, vp=1, active=0, vol=1000)),
]


class WeatherUpdateOracle:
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
            0x456c40: self._hook('setpal'),
            0x446f30: self._hook('grid', 0),
            0x45b5c0: self._hook('log'),
            0x445f20: self._hook('fade', COL),
            0x43e710: self._hook('sound'),
            0x434380: self._hook('spawn'),
        })
        return vm

    def observe(self, vm, original, wtype=0, vp=0, active=0, finish=0, timer=0.0,
                elapsed=0.0, tick=0, r_verts=0, r_pairs=0, s_verts=0, s_pairs=0,
                phase=0.0, speed=0.0, vol=0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x4bb08c, words(12345))
        vm.write(0x55306c, words(0))
        vm.write(0x54f980, struct.pack('<d', timer))
        vm.write(0x5287f8, words(4))
        vm.write(0x552f30, words(active, 0))
        vm.write(0x553774, words(wtype))
        vm.write(0x54f98c, words(vp))
        vm.write(0x4949a4, words(0))
        vm.write(0x54f9cc, words(PLC))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x563c34, words(RAIN))
        vm.write(0x563c30, words(SNOW))
        vm.write(0x54f900, words(COL))
        vm.write(0x552f60, words(ROAD))
        vm.write(0x5285d8, struct.pack('<d', elapsed))
        vm.write(0x552f5c, words(240))
        vm.write(0x552d80, words(320))
        vm.write(0x553084, words(0))
        vm.write(0x527f74, words(7))
        vm.write(0x553030, words(DESCS))
        vm.write(0x563cf4, words(tick))
        vm.write(0x525e50, words(1, 2))
        vm.write(0x525e30, struct.pack('<dd', phase, 0.0))
        vm.write(0x563d28, words(0, 0))
        vm.write(0x563d38, words(0, 0))
        vm.write(VOICE + 0x38, words(vol))
        vm.write(RAIN, words(r_verts, r_pairs))
        vm.write(SNOW, words(s_verts, s_pairs))
        vm.write(RACERS + 0x00, struct.pack('<ddd', 100.0, 200.0, 300.0))
        vm.write(RACERS + 0x48, struct.pack('<dd', 10.0, 20.0))
        vm.write(RACERS + 0x100, struct.pack('<d', 0.3))
        vm.write(RACERS + 0x118, struct.pack('<d', speed))
        vm.write(RACERS + 0x528, words(finish))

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

        rm = list(struct.unpack('<4i', bytes(uc.mem_read(RAIN, 16))))
        sm = list(struct.unpack('<4i', bytes(uc.mem_read(SNOW, 16))))
        tick_out = struct.unpack('<i', bytes(uc.mem_read(0x563cf4, 4)))[0]
        vol_out = struct.unpack('<i', bytes(uc.mem_read(VOICE + 0x38, 4)))[0]
        wx = list(struct.unpack('<2i', bytes(uc.mem_read(0x563d28, 8))))
        wy = list(struct.unpack('<2i', bytes(uc.mem_read(0x563d38, 8))))
        return dict(final=dict(rm=rm, sm=sm, tick=tick_out, vol=vol_out, wx=wx, wy=wy),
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
    oracle = WeatherUpdateOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-weather-update-v1', owner, owner, '_Race_UpdateWeatherGeometry',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            'WEATHER_WORD(g_pRainMesh_P2,4) = 0;',
            'WEATHER_WORD(g_pRainMesh_P2,4) = 0;',
            'WEATHER_WORD(g_pRainMesh_P2,4) = 1;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
