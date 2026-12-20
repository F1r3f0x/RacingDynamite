"""Shared differential oracle for Lisa scene/object transform functions."""
import hashlib
import json
import math
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from lisa_gradient.runtime import authenticate
from matching_core import Coff
from port_harness_v2 import ReusableEmulator, execute_reusable
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

HEAP = 0x1000000
RAM_SIZE = 0x40000
CAM_VA = HEAP + 0x1000
SINE_VA = HEAP + 0x2000
COS_VA = SINE_VA + 900 * 4
VERT_VA = HEAP + 0x10000
VIS_OBJ_VA = HEAP + 0x14000
VIS_SUB_VA = HEAP + 0x15000
OBJ0_VA = HEAP + 0x16000
OBJ1_VA = HEAP + 0x16200
MESH0_VA = HEAP + 0x17000
MESH1_VA = HEAP + 0x17200

CHILD_CODE_BASE = 0x760000

GLOBALS = {
    '_g_lisaCamera': 0x63c5f0,
    '_g_lisaCosineBacking': 0x63b5f8,
    '_g_lisaSineBacking': 0x63b5f4,
    '_g_lisaSceneAngleScale': 0x47ae68,
    '_g_lisaSceneCameraMatrix': 0x4cdce8,
    '_g_lisaSceneOrientationMask': 0x49c9a8,
    '_g_lisaSceneOriginX': 0x50ddc8,
    '_g_lisaSceneOriginY': 0x50dde0,
    '_g_lisaSceneOriginZ': 0x50de04,
    '_g_lisaSceneProjectionDepth': 0x50ddfc,
    '_g_lisaSceneScale1024': 0x47ae70,
    '_g_lisaSceneScale256': 0x47ae88,
    '_g_lisaSceneScale262144': 0x47ae78,
    '_g_lisaSceneScale4096': 0x47ae80,
    '_g_lisaSceneScreenX': 0x4cdbbc,
    '_g_lisaSceneScreenY': 0x4cdbe8,
    '_g_lisaSceneTranslationMatrix': 0x4cdc60,
    '_g_lisaVertexStorage': 0x63c5ec,
    '_g_lisaVisibleObjects': 0x63c5cc,
    '_g_lisaVisibleSubmeshes': 0x63c5fc,
}

OBJECT_CASES = [
    ('basic-unwrapped', dict(x=10, y=-5, z=20, yaw=300, roll=450, pitch=120, verts=[(1, 2, 3), (-4, 5, 6), (10, -20, 30)])),
    ('negative-angle-wrap', dict(x=-3, y=8, z=15, yaw=-725, roll=-3601, pitch=-1, verts=[(5, 5, 5), (-10, 0, 20)])),
    ('positive-angle-wrap', dict(x=4, y=2, z=30, yaw=3605, roll=7200, pitch=4000, verts=[(0, 12, -6), (7, 8, 9)])),
    ('zero-vertices', dict(x=1, y=2, z=3, yaw=100, roll=200, pitch=300, verts=[])),
    ('depth-clamp-behind', dict(x=0, y=0, z=-50000, yaw=0, roll=0, pitch=0, verts=[(10, 20, -100), (-15, 25, -500)])),
]

SCENE_CASES = [
    ('mixed-objects-pos-orient', dict(
        cam_pos=(10.25, -4.5, 20.75), angles=(120.0, 350.0, 45.0), orient=1.0,
        scale_x=200, scale_y=180, depth=100, scr=(160, 100))),
    ('neg-orient-flag', dict(
        cam_pos=(-5.125, 2.0, 8.5), angles=(0.0, 90.0, -30.0), orient=-1.0,
        scale_x=240, scale_y=200, depth=80, scr=(320, 200))),
    ('panorama-scale-branch', dict(
        cam_pos=(3.5, 1.25, 15.0), angles=(60.0, 180.0, 15.0), orient=1.0,
        scale_x=320, scale_y=240, depth=120, scr=(320, 240))),
    ('zero-objects', dict(
        cam_pos=(1.0, 2.0, 3.0), angles=(10.0, 20.0, 30.0), orient=1.0,
        scale_x=150, scale_y=150, depth=64, scr=(160, 120), obj_count=0)),
]


def _sine_table_bytes():
    vals = []
    scale = math.pi / 1800.0
    for i in range(9000):
        vals.append(struct.unpack('<f', struct.pack('<f', math.sin(i * scale)))[0])
    return struct.pack('<9000f', *vals)


class TransformOracle:
    def __init__(self, symbol, entry, mode, prod_link_path=None):
        self.symbol = symbol
        self.entry = entry
        self.mode = mode  # 'object' or 'scene'
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        self.sine_bytes = _sine_table_bytes()
        self.runtime = authenticate(ROOT)

        link_path = prod_link_path
        if link_path is None:
            for i, a in enumerate(sys.argv):
                if a == '--production-link' and i + 1 < len(sys.argv):
                    link_path = Path(sys.argv[i + 1])
        assert link_path is not None, 'Pass --production-link'
        link = json.loads(Path(link_path).read_bytes())
        obj_path = Path(link_path).parent / 'lisa3d.obj'
        if not obj_path.exists() and 'manifest' in link:
            mf = json.loads(Path(link['manifest']).read_bytes())
            obj_path = ROOT / mf['objects']['decomp/src/lisa3d.c']['object']
        assert obj_path.exists(), f'Could not locate lisa3d.obj from {link_path}'
        owner = Coff(obj_path.read_bytes())

        self.functions = {}
        self.addr_map = {'__ftol': 0x46950c}
        next_addr = CHILD_CODE_BASE
        code, refs = owner.function(symbol)
        self.data = {t: GLOBALS[t] for _, t, k in refs if k == 6}
        pending = []
        for _, t, k in refs:
            if k == 20 and t not in self.addr_map:
                self.addr_map[t] = next_addr
                next_addr += 0x4000
                if t not in self.runtime:
                    pending.append(t)
        while pending:
            name = pending.pop()
            fcode, frefs = owner.function(name)
            self.functions[name] = (fcode, frefs)
            for _, t, k in frefs:
                if k == 20 and t not in self.addr_map:
                    self.addr_map[t] = next_addr
                    next_addr += 0x4000
                    if t not in self.runtime:
                        pending.append(t)
        self.child_end = next_addr
        self.calls = {t: self.addr_map[t] for _, t, k in refs if k == 20}

    def engine(self, code):
        regions = [(HEAP, bytes(RAM_SIZE), UC_PROT_ALL)]
        if code:
            regions.append((CHILD_CODE_BASE, bytes(self.child_end - CHILD_CODE_BASE), UC_PROT_ALL))
        vm = ReusableEmulator(BASE, self.image, regions, candidate_size=0x4000)
        if code:
            for name, (fcode, frefs) in self.functions.items():
                c_map = {t: self.addr_map[t] for _, t, k in frefs if k == 20}
                d_map = {t: GLOBALS[t] for _, t, k in frefs if k == 6}
                vm.uc.mem_write(self.addr_map[name], bind_body((fcode, frefs), self.addr_map[name], c_map, d_map))
            for name, (_, rcode) in self.runtime.items():
                if name in self.addr_map:
                    vm.uc.mem_write(self.addr_map[name], rcode)
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def _init_common(self, vm):
        vm.reset()
        vm.write(HEAP, b'\x00' * RAM_SIZE)
        vm.write(SINE_VA, self.sine_bytes)
        vm.write(0x63c5f0, struct.pack('<I', CAM_VA))
        vm.write(0x63b5f4, struct.pack('<I', SINE_VA))
        vm.write(0x63b5f8, struct.pack('<I', COS_VA))
        vm.write(0x63c5ec, struct.pack('<I', VERT_VA))
        vm.write(0x63c5cc, struct.pack('<I', VIS_OBJ_VA))
        vm.write(0x63c5fc, struct.pack('<I', VIS_SUB_VA))
        vm.write(0x47ae68, struct.pack('<d', -0.0017453292519943333))
        vm.write(0x47ae70, struct.pack('<d', 1024.0))
        vm.write(0x47ae88, struct.pack('<d', 256.0))
        vm.write(0x47ae78, struct.pack('<d', 262144.0))
        vm.write(0x47ae80, struct.pack('<d', 4096.0))

    def observe_object(self, vm, original, x, y, z, yaw, roll, pitch, verts):
        self._init_common(vm)
        uc = vm.uc
        tm = [4096, 256, -128, -256, 4096, 512, 128, -512, 4096]
        cm = [4096.0, 256.0, -128.0, -256.0, 4096.0, 512.0, 128.0, -512.0, 4096.0]
        vm.write(0x4cdc60, struct.pack('<9i', *tm))
        vm.write(0x4cdce8, struct.pack('<9f', *cm))
        vm.write(0x50ddc8, struct.pack('<i', 100))
        vm.write(0x50dde0, struct.pack('<i', -200))
        vm.write(0x50de04, struct.pack('<i', 300))
        vm.write(0x50ddfc, struct.pack('<i', 400))
        vm.write(0x4cdbbc, struct.pack('<i', 160 << 8))
        vm.write(0x4cdbe8, struct.pack('<i', 100 << 8))

        cam = bytearray(0xb0)
        struct.pack_into('<i', cam, 0x5c, 2)
        vm.write(CAM_VA, bytes(cam))

        obj = bytearray(0x30)
        struct.pack_into('<3h', obj, 0x18, yaw, roll, pitch)
        vm.write(OBJ0_VA, bytes(obj))

        mesh = bytearray(8 + len(verts) * 12)
        struct.pack_into('<i', mesh, 0, len(verts))
        for i, v in enumerate(verts):
            struct.pack_into('<3i', mesh, 8 + i * 12, *v)
        vm.write(MESH0_VA, bytes(mesh))

        sp = STACK
        vm.write(sp, words(STOP, x & 0xffffffff, y & 0xffffffff, z & 0xffffffff, OBJ0_VA, MESH0_VA))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, self.entry if original else CANDIDATE, STOP)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400

        return dict(
            final=dict(
                ret=uc.reg_read(UC_X86_REG_EAX),
                vcount=struct.unpack('<i', bytes(uc.mem_read(CAM_VA + 0x5c, 4)))[0],
                angles=list(struct.unpack('<3h', bytes(uc.mem_read(OBJ0_VA + 0x18, 6)))),
                verts=bytes(uc.mem_read(VERT_VA, 12 * 10)).hex(),
            ),
            accesses=[],
        )

    def observe_scene(self, vm, original, cam_pos, angles, orient, scale_x, scale_y, depth, scr, obj_count=2):
        self._init_common(vm)
        uc = vm.uc

        cam = bytearray(0xb0)
        struct.pack_into('<3d', cam, 0x00, *cam_pos)
        struct.pack_into('<3d', cam, 0x18, *angles)
        struct.pack_into('<d', cam, 0x30, orient)
        struct.pack_into('<i', cam, 0x5c, 5)
        struct.pack_into('<i', cam, 0x60, obj_count)
        struct.pack_into('<i', cam, 0x80, scale_x)
        struct.pack_into('<i', cam, 0x84, scale_y)
        struct.pack_into('<i', cam, 0x88, depth)
        struct.pack_into('<2i', cam, 0x9c, *scr)
        vm.write(CAM_VA, bytes(cam))

        # Object 0: unrotated (tests ry - vy!).
        obj0 = bytearray(0x30)
        struct.pack_into('<I', obj0, 0x04, MESH0_VA)
        struct.pack_into('<3i', obj0, 0x0c, 15, -2, 35)
        struct.pack_into('<3h', obj0, 0x18, 0, 0, 0)
        vm.write(OBJ0_VA, bytes(obj0))
        mesh0 = struct.pack('<2i6i', 2, 0, 1, 2, 3, -4, 5, 6)
        vm.write(MESH0_VA, mesh0)

        # Object 1: rotated (exercises object transform child!).
        obj1 = bytearray(0x30)
        struct.pack_into('<I', obj1, 0x04, MESH1_VA)
        struct.pack_into('<3i', obj1, 0x0c, 8, 6, 40)
        struct.pack_into('<3h', obj1, 0x18, 300, -150, 450)
        vm.write(OBJ1_VA, bytes(obj1))
        mesh1 = struct.pack('<2i6i', 2, 0, 2, -3, 4, 5, 1, -2)
        vm.write(MESH1_VA, mesh1)

        vm.write(VIS_OBJ_VA, struct.pack('<2I', OBJ0_VA, OBJ1_VA))

        sp = STACK
        vm.write(sp, words(STOP))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, self.entry if original else CANDIDATE, STOP)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400

        return dict(
            final=dict(
                vcount=struct.unpack('<i', bytes(uc.mem_read(CAM_VA + 0x5c, 4)))[0],
                tm=bytes(uc.mem_read(0x4cdc60, 36)).hex(),
                origins=[
                    struct.unpack('<i', bytes(uc.mem_read(a, 4)))[0]
                    for a in (0x50ddc8, 0x50dde0, 0x50de04, 0x50ddfc, 0x4cdbbc, 0x4cdbe8)
                ],
                submeshes=bytes(uc.mem_read(VIS_SUB_VA, 16)).hex(),
                verts=bytes(uc.mem_read(VERT_VA, 12 * 8)).hex(),
                orient_mask=struct.unpack('<i', bytes(uc.mem_read(0x49c9a8, 4)))[0],
            ),
            accesses=[],
        )

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        source_cases = OBJECT_CASES if self.mode == 'object' else SCENE_CASES
        fn = self.observe_object if self.mode == 'object' else self.observe_scene
        for label, args in source_cases:
            orig = fn(retail, True, **args)
            outcomes = {k: fn(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases
