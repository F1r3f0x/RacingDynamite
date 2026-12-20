"""Differential contract for Race_UpdateVehicleEffects (race_vehicle_effects.c)."""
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
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x42bc80
EXTENT = 9816
BODY_HASH = '027c71eb784c7e7cf7a4193fc855e128391ce502508e754bada9490ece35aad2'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x766000
WHEELS = 0x766200
DESCS = 0x766400
VOICE = 0x76c000
RNG_VAL = 0x76c100
END = 0x76d000

RACER_STRIDE = 0x484c
PLAYER_STRIDE = 0x4c
SKID_RECS = 0x5dfe70
PARTICLE_SCRATCH = 0x639330

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pRaceWheelModelGeometry563DA4': 0x563da4,
    '_g_pSkidObjectDescriptors': 0x563cec,
    '_g_raceParticleScratch': 0x639330,
    '_g_raceSetting552E58': 0x552e58,
    '_g_raceSetting563BE0': 0x563be0,
    '_g_raceSmokeFrames': 0x497ff8,
    '_g_skidAudioSpeedScale': 0x47a0a8,
    '_g_skidAudioUpdateScale': 0x47a0d8,
    '_g_skidFirstMoveError': 0x499390,
    '_g_skidGeometryRecords': 0x5dfe70,
    '_g_skidHalfPi': 0x47a080,
    '_g_skidHeightOffset': 0x47a0c8,
    '_g_skidInitialRemainder': 0x47a0e0,
    '_g_skidMaterialAudioData': 0x4973c0,
    '_g_skidObjectCursor': 0x5532f0,
    '_g_skidParticleDrag': 0x47a0b8,
    '_g_skidParticleVerticalBase': 0x47a0b0,
    '_g_skidPositionScale': 0x47a098,
    '_g_skidRandomBase': 0x47a090,
    '_g_skidRandomSpan': 0x47a088,
    '_g_skidRandomVelocityScale': 0x47a0a0,
    '_g_skidSecondMoveError': 0x49936c,
    '_g_skidSegmentDistance': 0x47a0c0,
    '_g_skidSlipFirstHigh': 0x47a060,
    '_g_skidSlipFirstLow': 0x47a058,
    '_g_skidSlipSecondHigh': 0x47a070,
    '_g_skidSlipSecondLow': 0x47a068,
    '_g_skidSpeedThreshold': 0x47a078,
    '_g_skidUpdateRemainder': 0x47a0d0,
}

CALLS = {
    '_Audio_ResolveVoiceHandle': 0x457aa0,
    '_Lisa_MoveDynamicObject': 0x446eb0,
    '_Lisa_SetDynamicObjectMesh': 0x447070,
    '_Lisa_UpdateObjectSpatialGrid': 0x446f30,
    '_Log_Printf': 0x45b5c0,
    '_Race_PlaySpatialSound': 0x43e710,
    '_Random_GetUnitFloat': 0x446180,
    '_Race_PublishSceneryParticle': 0x434380,
    '__CIfmod': 0x46991a,
    '__ftol': FTOL,
}

CASES = [
    ('both-inactive-stop-pair1-voice', dict(act1=1, act2=1, voice_valid=1)),
    ('pair1-invalid-mat-and-force-ignored', dict(mat1=40, force1=1, act1=1, voice_valid=1)),
    ('pair1-begin-window1-mat9-remap', dict(mat1=9, slip1=1.0, spd=12.0, x1=100.0, z1=200.0, lx1=60, lz1=200)),
    ('pair1-begin-window2-force', dict(mat1=1, slip1=4.0, spd=5.0, force1=1, x1=50.0, z1=80.0, lx1=10, lz1=40)),
    ('pair1-active-particles-quad-same-voice', dict(mat1=1, pmat1=1, pmat1_snd=1, slip1=1.0, spd=15.0, act1=1, set_part=1, set_quad=1, x1=100.0, z1=100.0, lx1=50, lz1=100, voice_valid=1, yaw=0.3, pitch=0.2)),
    ('pair1-active-replace-voice-wrap-log', dict(mat1=1, pmat1=2, pmat1_snd=2, slip1=1.0, spd=15.0, act1=1, set_part=0, set_quad=1, cursor=699, desc_flag=1, grid_rc=1, x1=100.0, z1=100.0, lx1=50, lz1=100, voice_valid=1)),
    ('pair1-active-mat5-no-particles-short-dist', dict(mat1=5, pmat1=1, slip1=1.0, spd=15.0, act1=1, set_part=1, set_quad=1, x1=55.0, z1=100.0, lx1=50, lz1=100)),
    ('pair2-begin-slip-window1', dict(mat2=2, slip2=1.0, spd=15.0, x2=120.0, z2=220.0, lx2=80, lz2=220)),
    ('pair2-active-particles-quad-move', dict(mat2=2, pmat2=2, slip2=4.5, spd=15.0, act2=1, set_part=1, set_quad=1, x2=120.0, z2=220.0, lx2=60, lz2=220, yaw=-0.4, pitch=0.1)),
    ('pair2-active-quad-grid-error-wrap', dict(mat2=1, pmat2=1, slip2=1.0, spd=15.0, act2=1, set_part=0, set_quad=1, cursor=699, desc_flag=1, grid_rc=1, x2=120.0, z2=220.0, lx2=60, lz2=220)),
    ('pair2-speed-gate-10-strict', dict(mat2=1, slip2=1.0, spd=10.0, act2=1)),
    ('nan-slip-and-speed', dict(mat1=1, mat2=1, slip1=float('nan'), slip2=float('nan'), spd=float('nan'), act1=1, act2=1, voice_valid=1)),
]


class VehicleEffectsOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def _cstr(self, uc, addr):
        out = bytearray()
        for i in range(64):
            b = bytes(uc.mem_read(addr + i, 1))[0]
            if b == 0:
                break
            out.append(b)
        return out.decode('ascii', errors='replace')

    def observe(self, vm, original, mat1=0, pmat1=0, pmat1_snd=0, mat2=0, pmat2=0, slip1=0.0, slip2=0.0,
                spd=0.0, force1=0, act1=0, act2=0, set_part=0, set_quad=0, cursor=0,
                desc_flag=0, grid_rc=0, voice_valid=0, x1=0.0, z1=0.0, lx1=0, lz1=0,
                x2=0.0, z2=0.0, lx2=0, lz2=0, yaw=0.0, pitch=0.0, rng=0.5):
        vm.reset()
        uc = vm.uc
        events = []
        hooks = []

        def hook_ret(addr, fn):
            def cb(uc_, a, s, _):
                sp_ = uc_.reg_read(UC_X86_REG_ESP)
                ret = struct.unpack('<I', bytes(uc_.mem_read(sp_, 4)))[0]
                rc = fn(uc_, sp_)
                if rc is not None:
                    uc_.reg_write(UC_X86_REG_EAX, rc & 0xffffffff)
                uc_.reg_write(UC_X86_REG_ESP, sp_ + 4)
                uc_.reg_write(UC_X86_REG_EIP, ret)
            hooks.append(uc.hook_add(4, cb, begin=addr, end=addr))

        def do_particle(uc_, sp_):
            ptr = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            fields = struct.unpack('<23i', bytes(uc_.mem_read(ptr, 92)))
            events.append(('particle', ptr == PARTICLE_SCRATCH, fields))
            return 1

        def do_voice(uc_, sp_):
            h = struct.unpack('<i', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            events.append(('resolve_voice', h))
            return VOICE if voice_valid else 0

        def do_sound(uc_, sp_):
            args = struct.unpack('<7i2f', bytes(uc_.mem_read(sp_ + 4, 36)))
            events.append(('sound', *args[:7], round(args[7], 2), round(args[8], 2)))
            return 77

        def do_set_mesh(uc_, sp_):
            d_p, m_p, aux, a, b, rad, c = struct.unpack('<7I', bytes(uc_.mem_read(sp_ + 4, 28)))
            rec = struct.unpack('<46i', bytes(uc_.mem_read(m_p, 184)))
            events.append(('set_mesh', d_p - DESCS, m_p - SKID_RECS, aux, a, b, rad, c, rec))
            return 0

        def do_move(uc_, sp_):
            d_p = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            d = struct.unpack('<8i', bytes(uc_.mem_read(d_p, 32)))
            events.append(('move', d_p - DESCS, d))
            return 0

        def do_grid(uc_, sp_):
            d_p = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            d = struct.unpack('<8i', bytes(uc_.mem_read(d_p, 32)))
            events.append(('grid', d_p - DESCS, d))
            return grid_rc

        def do_log(uc_, sp_):
            fp = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            events.append(('log', self._cstr(uc_, fp)))
            return 0

        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(WHEELS + 4, struct.pack('<2i', 3, 6))
        vm.write(DESCS + cursor * 32 + 0x1c, struct.pack('<i', desc_flag))
        vm.write(VOICE + 0x10, struct.pack('<i', 1234))

        vm.write(RACERS + 0x08, struct.pack('<d', 5.0))
        vm.write(RACERS + 0x48, struct.pack('<d', x1))
        vm.write(RACERS + 0x50, struct.pack('<d', z1))
        vm.write(RACERS + 0x68, struct.pack('<d', x2))
        vm.write(RACERS + 0x70, struct.pack('<d', z2))
        vm.write(RACERS + 0x90, struct.pack('<d', slip1))
        vm.write(RACERS + 0xa0, struct.pack('<d', slip2))
        vm.write(RACERS + 0xf8, struct.pack('<d', yaw))
        vm.write(RACERS + 0x110, struct.pack('<d', pitch))
        vm.write(RACERS + 0x118, struct.pack('<d', spd))
        vm.write(RACERS + 0x150, struct.pack('<2i', mat2, pmat2))
        vm.write(RACERS + 0x158, struct.pack('<2i', mat1, pmat1))
        vm.write(RACERS + 0x168, struct.pack('<i', pmat1_snd))
        vm.write(RACERS + 0x298, struct.pack('<2i', act1, act2))
        vm.write(RACERS + 0x2c4, struct.pack('<2i', lx1, lz1))
        vm.write(RACERS + 0x2f0, struct.pack('<2i', lx2, lz2))
        vm.write(RACERS + 0x2f8, struct.pack('<i', force1))
        vm.write(RACERS + 0x99c, struct.pack('<i', 11))

        vm.write(0x5285c0, struct.pack('<i', 0))
        vm.write(0x552ffc, struct.pack('<I', PLAYERS))
        vm.write(0x5daffc, struct.pack('<I', RACERS))
        vm.write(0x563da4, struct.pack('<I', WHEELS))
        vm.write(0x563cec, struct.pack('<I', DESCS))
        vm.write(0x5532f0, struct.pack('<i', cursor))
        vm.write(0x552e58, struct.pack('<i', set_quad))
        vm.write(0x563be0, struct.pack('<i', set_part))

        vm.write(RNG_VAL, struct.pack('<d', rng))
        vm.write(0x446180, b'\xdd\x05' + struct.pack('<I', RNG_VAL) + b'\xc3')

        hook_ret(0x434380, do_particle)
        hook_ret(0x457aa0, do_voice)
        hook_ret(0x43e710, do_sound)
        hook_ret(0x447070, do_set_mesh)
        hook_ret(0x446eb0, do_move)
        hook_ret(0x446f30, do_grid)
        hook_ret(0x45b5c0, do_log)

        sp = STACK
        vm.write(sp, words(STOP))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
        for h in hooks:
            uc.hook_del(h)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        return dict(
            final=dict(
                cursor=struct.unpack('<i', bytes(uc.mem_read(0x5532f0, 4)))[0],
                act1=struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x298, 4)))[0],
                act2=struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x29c, 4)))[0],
                c1=list(struct.unpack('<11i', bytes(uc.mem_read(RACERS + 0x2a0, 44)))),
                c2=list(struct.unpack('<11i', bytes(uc.mem_read(RACERS + 0x2cc, 44)))),
                voice_handle=struct.unpack('<i', bytes(uc.mem_read(RACERS + 0x99c, 4)))[0],
                voice_freq=struct.unpack('<i', bytes(uc.mem_read(VOICE + 0x10, 4)))[0],
            ),
            accesses=events,
        )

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
    oracle = VehicleEffectsOracle()
    owner = 'decomp/src/race_vehicle_effects.c'
    run_contract_v2(
        'race-vehicle-effects-v1', owner, owner, '_Race_UpdateVehicleEffects',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '        *(int32_t *)(racer + 0x29c) = 0;',
            '= 0;',
            '= 2;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
