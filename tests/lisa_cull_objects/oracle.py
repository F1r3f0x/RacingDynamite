"""Differential oracle for Lisa_CullObjects (0x49470)."""
import json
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

ENTRY = 0x449470
HEAP = 0x1000000
RAM_SIZE = 0x20000
CAM_VA = HEAP + 0x1000
GRID_VA = HEAP + 0x2000
VIS_VA = HEAP + 0x4000
OBJ_BASE = HEAP + 0x5000
CHILD_CODE_BASE = 0x760000

ROWS_VA = 0x499fa0
OFFSETS_VA = 0x49a058

GLOBALS = {
    '_g_lisaCamera': 0x63c5f0,
    '_g_lisaCullBottom': 5037092,
    '_g_lisaCullClipDirty': 4835776,
    '_g_lisaCullLeft': 5299592,
    '_g_lisaCullNormals': 5037216,
    '_g_lisaCullNumeric': 4697664,
    '_g_lisaCullRight': 5299560,
    '_g_lisaCullScaleX': 5299620,
    '_g_lisaCullScaleY': 5037088,
    '_g_lisaCullTop': 5299500,
    '_g_lisaGridCells': 0x63b5ec,
    '_g_lisaGridColumns': 0x63c5b8,
    '_g_lisaRasterClipBottomBound': 4835896,
    '_g_lisaRasterClipLeftFixed': 4835884,
    '_g_lisaRasterClipRightBound': 4835892,
    '_g_lisaRasterClipTopBound': 4835888,
    '_g_lisaSceneCameraMatrix': 5037288,
    '_g_lisaVisibilityOffsets': OFFSETS_VA,
    '_g_lisaVisibilityRegion': 0x63c5d8,
    '_g_lisaVisibilityRowTemplate': ROWS_VA,
    '_g_lisaVisibleObjects': 0x63c5cc,
}

CASES = [
    ('square-unfiltered-dirty', dict(
        side=3, region=0, dirty=1, cam_pos=(1024.0, 10.0, 1024.0),
        angles=(300.0, 450.0, 150.0), scale=(200, 180), scr=(160, 100))),
    ('square-filtered-dirty', dict(
        side=3, region=7, dirty=1, cam_pos=(1024.0, -20.0, 1024.0),
        angles=(120.0, -250.0, 60.0), scale=(240, 200), scr=(160, 100))),
    ('square-cached-clean', dict(
        side=3, region=0, dirty=0, cam_pos=(1024.0, 0.0, 1024.0),
        angles=(0.0, 900.0, 0.0), scale=(200, 180), scr=(160, 100))),
    ('template-unfiltered-dirty', dict(
        side=0, region=0, dirty=1, cam_pos=(2048.0, 50.0, 2048.0),
        angles=(400.0, 1200.0, -100.0), scale=(220, 190), scr=(160, 100))),
    ('template-filtered-dirty', dict(
        side=0, region=3, dirty=1, cam_pos=(2048.0, 50.0, 2048.0),
        angles=(200.0, 600.0, 50.0), scale=(200, 180), scr=(160, 100))),
    ('zero-radius-exact-planes', dict(
        side=2, region=0, dirty=1, cam_pos=(512.0, 0.0, 512.0),
        angles=(0.0, 0.0, 0.0), scale=(200, 180), scr=(160, 100), zero_rad=True)),
    ('negative-radius-reject', dict(
        side=2, region=0, dirty=1, cam_pos=(512.0, 0.0, 512.0),
        angles=(0.0, 0.0, 0.0), scale=(200, 180), scr=(160, 100), neg_rad=True)),
]


class CullObjectsOracle:
    def __init__(self, prod_link_path=None):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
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

        code, refs = owner.function('_Lisa_CullObjects')
        self.data = {t: GLOBALS[t] for _, t, k in refs if k == 6}
        self.addr_map = {'__ftol': 0x46950c}
        self.functions = {}
        next_addr = CHILD_CODE_BASE
        for _, t, k in refs:
            if k == 20 and t not in self.addr_map:
                self.addr_map[t] = next_addr
                next_addr += 0x4000
                if t not in self.runtime:
                    fcode, frefs = owner.function(t)
                    self.functions[t] = (fcode, frefs)
        self.child_end = next_addr
        self.calls = {t: self.addr_map[t] for _, t, k in refs if k == 20}

    def engine(self, code):
        regions = [(HEAP, bytes(RAM_SIZE), UC_PROT_ALL)]
        if code:
            regions.append((CHILD_CODE_BASE, bytes(max(0x1000, self.child_end - CHILD_CODE_BASE)), UC_PROT_ALL))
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

    def _make_obj(self, va, x, y, z, radius, opt_c, link=0, stale=False):
        buf = bytearray(0x30)
        struct.pack_into('<I', buf, 0x00, (va + 4) if stale else va)
        struct.pack_into('<3i', buf, 0x0c, x, y, z)
        struct.pack_into('<h', buf, 0x22, radius)
        struct.pack_into('<h', buf, 0x24, opt_c)
        struct.pack_into('<I', buf, 0x26, link)
        return bytes(buf)

    def observe(self, vm, original, side, region, dirty, cam_pos, angles, scale, scr,
                zero_rad=False, neg_rad=False):
        vm.reset()
        uc = vm.uc
        vm.write(HEAP, b'\x00' * RAM_SIZE)
        vm.write(GLOBALS['_g_lisaCamera'], struct.pack('<I', CAM_VA))
        vm.write(GLOBALS['_g_lisaGridCells'], struct.pack('<I', GRID_VA))
        vm.write(GLOBALS['_g_lisaGridColumns'], struct.pack('<i', 16))
        vm.write(GLOBALS['_g_lisaVisibleObjects'], struct.pack('<I', VIS_VA))
        vm.write(GLOBALS['_g_lisaVisibilityRegion'], struct.pack('<i', region))
        vm.write(GLOBALS['_g_lisaRasterClipLeftFixed'], struct.pack('<i', 0))
        vm.write(GLOBALS['_g_lisaRasterClipRightBound'], struct.pack('<i', 320 << 8))
        vm.write(GLOBALS['_g_lisaRasterClipTopBound'], struct.pack('<i', 0))
        vm.write(GLOBALS['_g_lisaRasterClipBottomBound'], struct.pack('<i', 200 << 8))

        # Populate cull cache: if dirty==0, pre-match values with known normals!
        if dirty:
            vm.write(GLOBALS['_g_lisaCullClipDirty'], struct.pack('<i', 1))
            vm.write(GLOBALS['_g_lisaCullNormals'], b'\x00' * 60)
        else:
            vm.write(GLOBALS['_g_lisaCullClipDirty'], struct.pack('<i', 0))
            vm.write(GLOBALS['_g_lisaCullLeft'], struct.pack('<i', -(scr[0] << 8)))
            vm.write(GLOBALS['_g_lisaCullRight'], struct.pack('<i', (320 - scr[0]) << 8))
            vm.write(GLOBALS['_g_lisaCullTop'], struct.pack('<i', -(scr[1] << 8)))
            vm.write(GLOBALS['_g_lisaCullBottom'], struct.pack('<i', (200 - scr[1]) << 8))
            vm.write(GLOBALS['_g_lisaCullScaleX'], struct.pack('<i', scale[0]))
            vm.write(GLOBALS['_g_lisaCullScaleY'], struct.pack('<i', scale[1]))
            pre_normals = [
                100.0, 0.0, 50.0,
                -100.0, 0.0, 50.0,
                0.0, 100.0, 50.0,
                0.0, -100.0, 50.0,
                1.0, 2.0, 3.0,
            ]
            vm.write(GLOBALS['_g_lisaCullNormals'], struct.pack('<15f', *pre_normals))

        # Numeric table and visibility templates
        vm.write(GLOBALS['_g_lisaCullNumeric'], struct.pack(
            '<4d2f', 0.01, 0.0017453292519943333, -256.0, 1000.0, 1000.0, 262144.0))
        rows = (0, 0, 0, 4, -4, 3, -3, -5000)
        vm.write(ROWS_VA, struct.pack(f'<{len(rows)}i', *rows))
        vm.write(OFFSETS_VA, b'\x00' * 10368)

        cam = bytearray(0xb0)
        struct.pack_into('<3d', cam, 0x00, *cam_pos)
        struct.pack_into('<3d', cam, 0x18, *angles)
        struct.pack_into('<i', cam, 0x5c, 0)
        struct.pack_into('<i', cam, 0x60, 99)
        struct.pack_into('<i', cam, 0x64, 77)
        struct.pack_into('<2i', cam, 0x80, *scale)
        struct.pack_into('<2i', cam, 0x9c, *scr)
        struct.pack_into('<i', cam, 0xa4, side)
        vm.write(CAM_VA, bytes(cam))

        # Place objects across grid cells
        r0 = 0 if zero_rad else (-50 if neg_rad else 500)
        r1 = 0 if zero_rad else (-50 if neg_rad else 200)
        o0 = OBJ_BASE + 0x000
        o1 = OBJ_BASE + 0x040
        o2 = OBJ_BASE + 0x080
        o3 = OBJ_BASE + 0x0c0
        o4 = OBJ_BASE + 0x100
        cx, cy, cz = int(cam_pos[0]), int(cam_pos[1]), int(cam_pos[2])
        vm.write(o0, self._make_obj(o0, cx, cy, cz + 2000, r0, 0, link=o1))
        vm.write(o1, self._make_obj(o1, cx + 100, cy, cz + 500, r1, 7, link=o2))
        vm.write(o2, self._make_obj(o2, cx, cy, cz + 500, 100, 3, link=0, stale=True))
        vm.write(o3, self._make_obj(o3, cx, cy, cz - 5000, 50, 0, link=o4, stale=True))  # stale head suppresses o4
        vm.write(o4, self._make_obj(o4, cx, cy, cz + 100, 500, 0, link=0))

        # Populate several cells near center
        cell_x = cx // 256
        cell_z = cz // 256
        vm.write(GRID_VA + (cell_z * 16 + cell_x) * 4, struct.pack('<I', o0))
        if cell_x + 1 < 16:
            vm.write(GRID_VA + (cell_z * 16 + cell_x + 1) * 4, struct.pack('<I', o3))
        if cell_x > 0:
            vm.write(GRID_VA + (cell_z * 16 + cell_x - 1) * 4, struct.pack('<I', o4))
        # Also populate a cell reachable in template mode
        if side == 0:
            vm.write(GRID_VA + (cell_z * 16 + cell_x + 2) * 4, struct.pack('<I', o0))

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

        vis_cnt = struct.unpack('<i', bytes(uc.mem_read(CAM_VA + 0x60, 4)))[0]
        raw_cnt = struct.unpack('<i', bytes(uc.mem_read(CAM_VA + 0x64, 4)))[0]
        return dict(
            final=dict(
                ret=uc.reg_read(UC_X86_REG_EAX),
                raw_cnt=raw_cnt,
                vis_cnt=vis_cnt,
                vis=bytes(uc.mem_read(VIS_VA, vis_cnt * 4)).hex(),
                dirty=struct.unpack('<i', bytes(uc.mem_read(GLOBALS['_g_lisaCullClipDirty'], 4)))[0],
                cache=[
                    struct.unpack('<i', bytes(uc.mem_read(GLOBALS[k], 4)))[0]
                    for k in ('_g_lisaCullLeft', '_g_lisaCullRight', '_g_lisaCullTop',
                              '_g_lisaCullBottom', '_g_lisaCullScaleX', '_g_lisaCullScaleY')
                ],
                normals=bytes(uc.mem_read(GLOBALS['_g_lisaCullNormals'], 60)).hex(),
                matrix=bytes(uc.mem_read(GLOBALS['_g_lisaSceneCameraMatrix'], 36)).hex(),
            ),
            accesses=[],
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
