"""Differential contract for Race_CollectClearanceEdges (race_dynamics.c)."""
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

ENTRY = 0x428b90
EXTENT = 1284
BODY_HASH = 'f81c6b5da1ee86d66b86f32df787efcccefaf12171f241e0f8776ec197f69ad7'

CAMERA = 0x710000
VISIBLE = 0x711000
OBJ_A = 0x712000
OBJ_B = 0x713000
MESH_A = 0x714000
MESH_B = 0x715000
OUT = 0x716000
END = 0x717000

DATA = {
    '_g_CurrentTrackIndex': 0x552fc4,
    '_g_lisaCamera': 0x63c5f0,
    '_g_lisaVisibleObjects': 0x63c5cc,
    '_g_raceClearanceEdges': 0x4c5b08,
}
CALLS = {'__ftol': FTOL}

CASES = [
    ('empty-visible', dict(track=0, x=0, y=0, z=0, mode=0, objs=[])),
    ('single-tri-mode0', dict(track=0, x=100, y=0, z=100, mode=0, objs=[
        dict(px=100, py=0, pz=100, opt_a=10, mat=5, verts=[(0, 0, 0), (100, 0, 0), (0, 0, 100)]),
    ])),
    ('shared-edge-cancel', dict(track=2, x=0, y=0, z=0, mode=0, objs=[
        dict(px=0, py=0, pz=0, opt_a=0, mat=100, verts=[(0, 0, 0), (100, 0, 0), (0, 0, 100)],
             tris=[(100, 0, 1, 2), (101, 1, 0, 2)]),
    ])),
    ('gap-20-mutation-detect', dict(track=0, x=0, y=0, z=0, mode=0, objs=[
        dict(px=0, py=0, pz=0, opt_a=0, mat=5,
             verts=[(0, 0, 0), (100, 0, 0), (0, 0, 100), (20, 0, 0)],
             tris=[(5, 0, 1, 2), (5, 1, 3, 2)]),
    ])),
    ('material-115-mode0-skip', dict(track=3, x=0, y=0, z=0, mode=0, objs=[
        dict(px=0, py=0, pz=0, opt_a=0, mat=115, verts=[(0, 0, 0), (50, 0, 0), (0, 0, 50)]),
    ])),
    ('material-115-mode1-keep', dict(track=6, x=0, y=0, z=0, mode=1, objs=[
        dict(px=0, py=0, pz=0, opt_a=0, mat=115, verts=[(0, 0, 0), (50, 0, 0), (0, 0, 50)]),
    ])),
    ('opt-a-100-skip', dict(track=1, x=0, y=0, z=0, mode=0, objs=[
        dict(px=0, py=0, pz=0, opt_a=100, mat=5, verts=[(0, 0, 0), (50, 0, 0), (0, 0, 50)]),
    ])),
    ('outside-vertical-limit', dict(track=6, x=0, y=200, z=0, mode=0, objs=[
        dict(px=0, py=0, pz=0, opt_a=0, mat=5, verts=[(0, 0, 0), (50, 0, 0), (0, 0, 50)]),
    ])),
    ('two-objects-distinct', dict(track=5, x=50, y=0, z=50, mode=1, objs=[
        dict(px=0, py=0, pz=0, opt_a=1, mat=10, verts=[(0, 0, 0), (40, 0, 0), (0, 0, 40)]),
        dict(px=100, py=0, pz=100, opt_a=2, mat=120, verts=[(0, 0, 0), (0, 0, 60), (60, 0, 0)]),
    ])),
]


def _write_mesh(vm, addr, verts, tris):
    buf = struct.pack('<ii', len(verts), len(tris))
    for vx, vy, vz in verts:
        buf += struct.pack('<iii', vx, vy, vz)
    for mat, a, b, c in tris:
        poly = [0] * 11
        poly[0] = (mat & 0xffff) << 16
        poly[1], poly[2], poly[3] = a, b, c
        buf += struct.pack('<11I', *poly)
    vm.write(addr, buf)


def _write_obj(vm, addr, px, py, pz, opt_a, mesh_addr):
    buf = struct.pack('<IIIiiiHHHHHHI', addr, mesh_addr, 0, px, py, pz, 0, 0, 0, opt_a, 0, 0, 0)
    vm.write(addr, buf[:36] + b'\x00' * 4)


class ClearanceOracle:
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
        vm = ReusableEmulator(BASE, self.image, [(CAMERA, bytes(END - CAMERA), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, track, x, y, z, mode, objs):
        vm.reset()
        uc = vm.uc
        vm.write(0x4c5b08 - 0x100, b'\x00' * 0x1000)
        vm.write(OUT, b'\x00' * 0x1000)
        vm.write(0x552fc4, words(track))
        vm.write(0x63c5f0, words(CAMERA))
        vm.write(0x63c5cc, words(VISIBLE))
        vm.write(CAMERA, b'\x00' * 0x200)
        vm.write(CAMERA + 0x60, words(len(objs)))
        obj_addrs = [OBJ_A, OBJ_B]
        mesh_addrs = [MESH_A, MESH_B]
        for idx, obj in enumerate(objs):
            tris = obj.get('tris', [(obj['mat'], 0, 1, 2)])
            _write_mesh(vm, mesh_addrs[idx], obj['verts'], tris)
            _write_obj(vm, obj_addrs[idx], obj['px'], obj['py'], obj['pz'], obj['opt_a'], mesh_addrs[idx])
            vm.write(VISIBLE + idx * 4, words(obj_addrs[idx]))
        vm.write(STACK, struct.pack('<IIiiii', STOP, OUT, x, y, z, mode))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults, f'original={original} faults={faults} eip={hex(uc.reg_read(UC_X86_REG_EIP))}'
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        ret = struct.unpack('<i', struct.pack('<I', uc.reg_read(UC_X86_REG_EAX) & 0xffffffff))[0]
        n = max(0, min(ret, 32))
        out_bytes = bytes(uc.mem_read(OUT, n * 32))
        out_vals = list(struct.unpack(f'<{n * 4}d', out_bytes)) if n else []
        return dict(final=dict(ret=ret, out=out_vals), accesses=[])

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
    oracle = ClearanceOracle()
    owner = 'decomp/src/race_dynamics.c'
    run_contract_v2(
        'race-dynamics-clearance-v1', owner, owner, '_Race_CollectClearanceEdges',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('difference=(int32_t)(first->x1-second->x2);\n                if(ABS32(difference)<16) {', '<16', '<32')},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
