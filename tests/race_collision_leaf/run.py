"""Differential contract for Race_FindGroundTriangle (race_collision_leaf.c)."""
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

ENTRY = 0x428730
EXTENT = 1106
BODY_HASH = 'c4587ed6b493c7f1d44a01bb04c503128fe90a25382671b9b73d820dac167783'

# Private heap region away from CANDIDATE (0x700000) and image globals
HEAP = 0x760000
RACERS = 0x760000
CONFIGS = 0x765000
CAMERA = 0x766000
VISIBLE = 0x766200
OBJ0 = 0x766400
OBJ1 = 0x766500
MESH0 = 0x766800
END = 0x768000

STATE_VA = 0x4c57d0
STATE_SIZE = 796

DATA = {
    '_g_lisaCamera': 0x63c5f0,
    '_g_lisaVisibleObjects': 0x63c5cc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pVehicleConfigs': 0x5daff4,
    '_g_raceCollisionLeafCameraHeight': 0x479e10,
    '_g_raceCollisionLeafState': STATE_VA,
}
CALLS = {
    '__ftol': FTOL,
    '_Lisa_CollectOrthographicVisibleObjects': 0x448c30,
}

CASES = [
    ('empty-visible', dict(mode='empty')),
    ('wrong-kind-skip', dict(mode='wrong_kind')),
    ('outside-radius-skip', dict(mode='outside_radius')),
    ('near-hit-normal', dict(mode='hit_normal')),
    ('wide-radius-hit', dict(mode='hit_wide')),
    ('miss-parity-even', dict(mode='miss_parity')),
]


class CollisionLeafOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def _hook_cull(self, uc, addr, size, _):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
        self.events.append('_Lisa_CollectOrthographicVisibleObjects')
        uc.reg_write(UC_X86_REG_EAX, 0)
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {0x448c30: self._hook_cull})
        return vm

    def _write_mesh(self, vm, addr, v0, v1, v2):
        # Mesh layout: [0]=vertex_count, [4]=tri_count, vertices at +8 (3*int32), tris at +8+vc*12 (44 bytes: [4,8,12]=i0,i1,i2)
        buf = bytearray(8 + 3 * 12 + 44)
        struct.pack_into('<ii', buf, 0, 3, 1)
        struct.pack_into('<iii', buf, 8, *v0)
        struct.pack_into('<iii', buf, 20, *v1)
        struct.pack_into('<iii', buf, 32, *v2)
        tri_off = 8 + 3 * 12
        struct.pack_into('<IIII', buf, tri_off, 0, 0, 1, 2)
        vm.write(addr, bytes(buf))

    def _write_obj(self, vm, addr, self_id, mesh_ptr, ox, oy, oz, kind, option_b):
        buf = bytearray(0x40)
        struct.pack_into('<II', buf, 0x00, self_id, mesh_ptr)
        struct.pack_into('<iii', buf, 0x0c, ox, oy, oz)
        struct.pack_into('<hh', buf, 0x1e, kind, option_b)
        vm.write(addr, bytes(buf))

    def observe(self, vm, original, mode='empty'):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(STATE_VA, b'\xaa' * STATE_SIZE)
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x5daff4, words(CONFIGS))
        vm.write(0x63c5f0, words(CAMERA))
        vm.write(0x63c5cc, words(VISIBLE))

        # Racer state fields
        vm.write(RACERS + 0x00, struct.pack('<ddd', 100.0, 200.0, 300.0))
        vm.write(CONFIGS + 0x58, struct.pack('<dd', 10.0, 20.0))
        vm.write(RACERS + 0x274, words(1 if mode == 'hit_wide' else 0))

        # Query coordinates (x, y, z, racer_index)
        qx, qy, qz = 100, 10, 100
        if mode == 'empty':
            vm.write(CAMERA + 0x60, words(0))
        elif mode == 'wrong_kind':
            self._write_mesh(vm, MESH0, (0, 0, 0), (400, 0, 0), (0, 0, 400))
            self._write_obj(vm, OBJ0, 0x1111, MESH0, 0, 0, 0, 299, 7)
            self._write_obj(vm, OBJ1, 0x2222, MESH0, 0, 0, 0, 350, 9)
            vm.write(VISIBLE, words(OBJ0, OBJ1))
            vm.write(CAMERA + 0x60, words(2))
        elif mode == 'outside_radius':
            self._write_mesh(vm, MESH0, (0, 0, 0), (400, 0, 0), (0, 0, 400))
            self._write_obj(vm, OBJ0, 0x3333, MESH0, 700, 0, 0, 300, 5)
            vm.write(VISIBLE, words(OBJ0))
            vm.write(CAMERA + 0x60, words(1))
            qx = 100  # |100 - 700| == 600, not < 600
        elif mode == 'hit_normal':
            self._write_mesh(vm, MESH0, (0, 0, 0), (400, 0, 0), (0, 0, 400))
            self._write_obj(vm, OBJ0, 0x4444, MESH0, 50, 5, 50, 300, 11)
            vm.write(VISIBLE, words(OBJ0))
            vm.write(CAMERA + 0x60, words(1))
            qx, qy, qz = 100, 10, 100  # local (50, 5, 50) inside triangle
        elif mode == 'hit_wide':
            self._write_mesh(vm, MESH0, (-1000, 0, -500), (1000, 0, -500), (0, 0, 1000))
            self._write_obj(vm, OBJ0, 0x5555, MESH0, 850, 0, 0, 320, 13)
            vm.write(VISIBLE, words(OBJ0))
            vm.write(CAMERA + 0x60, words(1))
            qx, qy, qz = 100, 0, 0  # local (-750, 0, 0), |dx|=750 < 900, inside triangle
        elif mode == 'miss_parity':
            self._write_mesh(vm, MESH0, (0, 0, 0), (400, 0, 0), (0, 0, 400))
            self._write_obj(vm, OBJ0, 0x6666, MESH0, 0, 0, 0, 305, 17)
            vm.write(VISIBLE, words(OBJ0))
            vm.write(CAMERA + 0x60, words(1))
            qx, qy, qz = 300, 10, 300  # outside x+z <= 400

        sp = STACK
        vm.write(sp, words(STOP, qx, qy, qz, 0))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        ret_ptr = uc.reg_read(UC_X86_REG_EAX)
        state = struct.unpack('<16I', bytes(uc.mem_read(STATE_VA, 64)))
        cam_y = struct.unpack('<d', bytes(uc.mem_read(CAMERA + 0x08, 8)))[0]
        cam_88 = struct.unpack('<i', bytes(uc.mem_read(CAMERA + 0x88, 4)))[0]
        return dict(
            final=dict(
                ret_ptr=ret_ptr,
                state_head=list(state),
                cam_y=cam_y,
                cam_88=cam_88,
            ),
            accesses=list(self.events),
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
    oracle = CollisionLeafOracle()
    owner = 'decomp/src/race_collision_leaf.c'
    run_contract_v2(
        'race-collision-leaf-v1', owner, owner, '_Race_FindGroundTriangle',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '        if (CL_ABS32(x) < radius && CL_ABS32(z) < radius && near_height == 1) {',
            'near_height == 1',
            'near_height == 0',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
