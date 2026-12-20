"""Differential contract for Race_ResetVehicleToRoad (race.c road reset, body/wheel rebuild, camera publish)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x435910
EXTENT = 4210
BODY_HASH = '1e6141757e224e945197fa5f134f580cdc7103dcfee48989e114e49ba5d4572a'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x769200
CONFIGS = 0x769400
CAMERAS = 0x769600
LISA_CAM = 0x769a00
ROAD = 0x769c00
PLC = 0x769e00
MSH = 0x76a000
SEG = 0x76a200
PLACE = 0x76a300
GROUND = 0x76a400
DESCS = 0x76a500
WHEEL_GEOM = 0x76a600
WHEEL_MESH = 0x76a900
END = 0x76b000

STRINGS_BASE = 0x770000
STUB_BASE = 0x780000
STUB_GROUND = 0x780000
STUB_RESET_CAM = 0x780100
STUB_SET_MESH = 0x780200
STUB_LOG = 0x780300
STUB_UPDATE_OBJ = 0x780400

RACER_STRIDE = 0x484c
PLAYER_STRIDE = 0x4c
CONFIG_STRIDE = 0xc8
CAM_STRIDE = 0x1d0

DATA = {
    '_g_ActiveVehicleIndex': 0x5285c0,
    '_g_TrackSplineCount': 0x5287f8,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pVehicleConfigs': 0x5daff4,
    '_g_pVehicleCameraStates': 0x563d54,
    '_g_lisaCamera': 0x63c5f0,
    '_g_lisaVisibilityRegion': 0x63c5d8,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_pActivePLC': 0x54f9cc,
    '_g_pActiveMSH': 0x525e60,
    '_g_TrackSegmentTable': 0x552e40,
    '_g_roadPlacementLookup553784': 0x553784,
    '_g_pRaceCarDescriptors5DB02C': 0x5db02c,
    '_g_ghostCarModels5DB000': 0x5db000,
    '_g_ghostWheelModels552E60': 0x552e60,
    '_g_ghostWheelOffsetX5533B0': 0x5533b0,
    '_g_ghostWheelOffsetZ553300': 0x553300,
    '_g_pRaceWheelModelGeometry563DA4': 0x563da4,
    '_g_raceWheelGeometryScratch': 0x5537d0,
    '_g_raceRoadResetQuarterTurn': 0x47a540,
    '_g_raceRoadResetZero': 0x47a548,
    '_g_raceRoadResetTurn': 0x47a550,
    '_g_raceRoadResetAngleDegrees': 0x47a560,
    '_g_raceRoadResetAngleUnits': 0x47a568,
    '_g_raceRoadResetCameraScale': 0x47a570,
    '_g_raceRoadResetMeshError': 0x499248,
    '_g_raceRoadResetGroundError': 0x4994cc,
}

CALLS = {
    '_Race_QueryGroundSurface': 0x427dc0,
    '_Lisa_CollectOrthographicVisibleObjects': 0x448c30,
    '_Lisa_SetDynamicObjectMesh': 0x447070,
    '_Log_Printf': 0x45b5c0,
    '_Race_UpdateVehicleObjects': 0x43d540,
    '__ftol': FTOL,
}

CASES = [
    ('forward-normal', dict(spline=0, active=0, wrecked=0)),
    ('forward-wrap-heading', dict(spline=1, active=0, wrecked=0)),
    ('fallback-out-of-range', dict(spline=9, active=0, wrecked=0)),
    ('reverse-normal', dict(spline=-1, active=0, wrecked=0)),
    ('reverse-marker-10000', dict(spline=-2, active=0, wrecked=0)),
    ('reverse-gap-skip', dict(spline=-3, active=0, wrecked=0)),
    ('ground-retry-succeeds', dict(spline=0, active=0, ground_mode=1)),
    ('ground-double-fail-logs', dict(spline=0, active=0, ground_mode=2)),
    ('wrecked-mesh-and-wheels', dict(spline=0, active=1, wrecked=1, mesh_rc=0, player_type=1)),
    ('wrecked-mesh-error-logs', dict(spline=0, active=1, wrecked=1, mesh_rc=1, player_type=2)),
]


class RoadResetOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def _make_stub(self, addr):
        return b'\x31\xc0\xc3'  # xor eax, eax; ret

    def engine(self, code):
        vm = ReusableEmulator(
            BASE, self.image,
            [(HEAP, bytes(END - HEAP), UC_PROT_ALL),
             (STUB_BASE, bytes(0x1000), UC_PROT_ALL)],
            candidate_size=0x3000,
        )
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        for stub in (STUB_GROUND, STUB_RESET_CAM, STUB_SET_MESH, STUB_LOG, STUB_UPDATE_OBJ):
            vm.uc.mem_write(stub, b'\x31\xc0\xc3')
        return vm

    def observe(self, vm, original, spline=0, active=0, wrecked=0, ground_mode=0, mesh_rc=0, player_type=0):
        vm.reset()
        uc = vm.uc
        events = []

        # Hook callees by trapping at their VAs
        from unicorn.x86_const import UC_X86_REG_EIP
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
            hooks.append(uc.hook_add(1 << 2, cb, begin=addr, end=addr))  # UC_HOOK_CODE = 4

        def do_ground(uc_, sp_):
            x, y, z, mask, margin = struct.unpack('<iiiii', bytes(uc_.mem_read(sp_ + 4, 20)))
            events.append(('ground', x, y, z, mask, margin))
            call_n = sum(1 for e in events if e[0] == 'ground')
            if ground_mode == 2 or (ground_mode == 1 and call_n == 1):
                uc_.mem_write(GROUND, struct.pack('<16i', -1, 10, 100, -5, 1000, 50, 2000, 1060, 70, 2040, 0, 0, 0, 0, 0, 0))
            else:
                uc_.mem_write(GROUND, struct.pack('<16i', 1, 10, 100, -5, 1000, 50, 2000, 1060, 70, 2040, 0, 0, 0, 0, 0, 0))
            return GROUND

        def do_reset_cam(uc_, sp_):
            events.append(('reset_cam',))
            return 0

        def do_set_mesh(uc_, sp_):
            args = struct.unpack('<7I', bytes(uc_.mem_read(sp_ + 4, 28)))
            events.append(('set_mesh', args[0] - DESCS, args[1], args[2], args[3], args[4], args[5], args[6]))
            return mesh_rc

        def do_log(uc_, sp_):
            ptr = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            raw_s = bytes(uc_.mem_read(ptr, 64)).split(b'\0', 1)[0]
            events.append(('log', raw_s.hex()))
            return 0

        def do_update_obj(uc_, sp_):
            idx = struct.unpack('<i', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            events.append(('update_obj', idx))
            return None

        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x5537d0, b'\x00' * 0x4200)

        # Road sequence: 6 entries (stride 24)
        # entry 0 (fallback): sec=0, ang=2.0
        # entry 2 (spline 0): sec=0, ang=2.0
        # entry 3 (spline 1 / abs 1): sec=1, ang=0.5 (wraps!), rev_sec=1, rev_ang=3.0
        # entry 4 (abs 2): rev_sec=0x2710, rev_ang=2.5 (also tests negative fwd idx at spline=-2!)
        # entry 5 (abs 3): rev_sec=-2, rev_ang=1.0
        # entry 6 (abs 4): rev_sec=0, rev_ang=2.2, fwd_sec=1, fwd_ang=2.8
        road = bytearray(24 * 10)
        def set_fwd(i, sec, ang):
            struct.pack_into('<id', road, i * 24, sec, ang)
        def set_rev(i, sec, ang):
            struct.pack_into('<id', road, i * 24 + 0x0c, sec, ang)
        set_fwd(0, 0, 2.0)
        set_fwd(1, 0, 1.8)
        set_fwd(2, 0, 2.0)
        set_fwd(3, 1, 0.5)
        set_rev(3, 1, 3.0)
        set_fwd(4, 0, 2.1)
        set_rev(4, 0x2710, 2.5)
        set_fwd(5, 1, 2.2)
        set_rev(5, -2, 1.0)
        set_fwd(6, 1, 2.8)
        set_rev(6, 0, 2.4)
        # Also write valid entries before ROAD? Keep spline=-2 safe by storing at ROAD+48?
        # Wait: at spline=-2, seq + (-2)*24 + 0x30 = seq + 0x00 = entry 0! Safe!
        vm.write(ROAD, bytes(road))

        # Two PLC entries (stride 20, offset +0x14 reads Z)
        plc = bytearray(64)
        struct.pack_into('<5i', plc, 0, 0, 0, 0, 100, 200)
        struct.pack_into('<i', plc, 0x14, 300)
        struct.pack_into('<5i', plc, 20, 0, 0, 0, -50, 120)
        struct.pack_into('<i', plc, 20 + 0x14, 400)
        vm.write(PLC, bytes(plc))

        # MSH: 3 verts, 2 polys (one skipped >= 0x280000)
        msh = bytearray(256)
        struct.pack_into('<11i', msh, 0,
                         3, 2,
                         0, 10, 0,
                         30, 20, 0,
                         0, 30, 30)
        struct.pack_into('<4i', msh, 44, 0x10000, 0, 1, 2)
        struct.pack_into('<4i', msh, 44 + 0x2c, 0x280000, 0, 1, 2)
        vm.write(MSH, bytes(msh))

        vm.write(SEG, struct.pack('<6i', 7, 0, 0, 11, 0, 0))
        vm.write(PLACE, struct.pack('<6i', 3, 0, 0, 5, 0, 0))

        # Racer state
        racer_addr = RACERS + active * RACER_STRIDE
        vm.write(racer_addr + 0x364, struct.pack('<i', spline))
        vm.write(racer_addr + 0x558, struct.pack('<i', wrecked))
        vm.write(racer_addr + 0x55c, struct.pack('<i', 1))
        vm.write(racer_addr + 0x560, struct.pack('<i', 1))
        vm.write(racer_addr + 0x5ac, struct.pack('<i', 12))
        vm.write(racer_addr + 0x5b0, struct.pack('<i', 15))

        # Player state (car_id = 1)
        player_addr = PLAYERS + active * PLAYER_STRIDE
        vm.write(player_addr, struct.pack('<5i', 1, player_type, 0, 0, 9))

        # Config
        cfg_addr = CONFIGS + active * CONFIG_STRIDE
        vm.write(cfg_addr + 0x58, struct.pack('<dd', 12.5, 42.7))
        vm.write(cfg_addr + 0xc0, struct.pack('<d', 99.0))

        # Wheel geom & mesh for car_id=1
        for w in range(4):
            slot = 1 * 4 + w
            vm.write(WHEEL_GEOM + slot * 12, struct.pack('<3i', 2, 0, 0))
            maddr = WHEEL_MESH + w * 64
            vm.write(maddr + 8, struct.pack('<6i', 1 + w, 2 + w, 3 + w, 10 + w, 20 + w, 30 + w))
            vm.write(0x552e60 + slot * 4, struct.pack('<I', maddr))
            vm.write(0x5533b0 + slot * 4, struct.pack('<i', 100 + w))
            vm.write(0x553300 + slot * 4, struct.pack('<i', 200 + w))
        vm.write(0x5db000 + 4, struct.pack('<I', 0x00abcdef))

        # Globals
        vm.write(0x5285c0, struct.pack('<i', active))
        vm.write(0x5287f8, struct.pack('<i', 10))
        vm.write(0x5daffc, struct.pack('<I', RACERS))
        vm.write(0x552ffc, struct.pack('<I', PLAYERS))
        vm.write(0x5daff4, struct.pack('<I', CONFIGS))
        vm.write(0x563d54, struct.pack('<I', CAMERAS))
        vm.write(0x63c5f0, struct.pack('<I', LISA_CAM))
        vm.write(0x63c5d8, struct.pack('<i', 0))
        vm.write(0x552f60, struct.pack('<I', ROAD))
        vm.write(0x54f9cc, struct.pack('<I', PLC))
        vm.write(0x525e60, struct.pack('<I', MSH))
        vm.write(0x552e40, struct.pack('<I', SEG))
        vm.write(0x553784, struct.pack('<I', PLACE))
        vm.write(0x5db02c, struct.pack('<I', DESCS))
        vm.write(0x563da4, struct.pack('<I', WHEEL_GEOM))

        hook_ret(0x427dc0, do_ground)
        hook_ret(0x448c30, do_reset_cam)
        hook_ret(0x447070, do_set_mesh)
        hook_ret(0x45b5c0, do_log)
        hook_ret(0x43d540, do_update_obj)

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

        vis = struct.unpack('<i', bytes(uc.mem_read(0x63c5d8, 4)))[0]
        lcam = bytes(uc.mem_read(LISA_CAM, 0x8c))
        lcam_d = [round(struct.unpack_from('<d', lcam, o)[0], 8) for o in (0x00, 0x08, 0x10, 0x18, 0x20, 0x28, 0x80)]
        lcam_i = [struct.unpack_from('<i', lcam, o)[0] for o in (0x38, 0x7c, 0x88)]

        r = bytes(uc.mem_read(racer_addr, 0x5b4))
        rd = [round(struct.unpack_from('<d', r, o)[0], 8) for o in (0x00, 0x08, 0x10, 0x48, 0x50, 0x68, 0x70, 0xf8, 0x120, 0x128, 0x584, 0x58c)]
        ri = [struct.unpack_from('<i', r, o)[0] for o in (0x150, 0x154, 0x158, 0x15c, 0x170, 0x26c, 0x270, 0x27c, 0x364, 0x368, 0x558, 0x55c, 0x560)]

        cam_addr = CAMERAS + active * CAM_STRIDE
        c = bytes(uc.mem_read(cam_addr, 0xd8))
        cd = [round(struct.unpack_from('<d', c, o)[0], 8) for o in (0x28, 0x30, 0x68, 0x70, 0xac)]
        ci = struct.unpack_from('<i', c, 0xd4)[0]

        wheel0 = list(struct.unpack('<6i', bytes(uc.mem_read(0x5537d0 + active * 0x2080 + 8, 24))))
        return dict(final=dict(vis=vis, lcam_d=lcam_d, lcam_i=lcam_i, rd=rd, ri=ri, cd=cd, ci=ci, wheel0=wheel0),
                    accesses=events)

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
    oracle = RoadResetOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-road-reset-v1', owner, owner, '_Race_ResetVehicleToRoad',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            'sum_y = sum_y / sample_count + 0xfa;',
            '+ 0xfa;',
            '+ 0xfb;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
