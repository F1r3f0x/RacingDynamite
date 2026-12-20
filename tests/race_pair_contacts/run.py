"""Differential contract for Race_FindVehiclePairContacts (race.c vehicle-vs-vehicle quad contacts)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x40f050
EXTENT = 1693
BODY_HASH = '8478cb4cfeaded61babb3d2bde7dcd1a66eb636e4aa4d5a3be0cfdb829d91ea4'

HEAP = 0x760000
CAR_A = 0x760000
CAR_B = 0x760200
END = 0x761000
STATE_SIZE = 0x1d0

DATA = {
    '_g_raceCollisionPairEdges': 0x492ab0,
    '_g_raceCollisionPairX': 0x4c4b90,
    '_g_raceCollisionPairZ': 0x4c4b50,
    '_g_raceCollisionContactZero': 0x479328,
}
CALLS = {
    '_Menu_SignDouble': 0x40ffa0,
    '_Race_ResolveVehiclePairResponse': 0x40ec20,
    '_Race_TransformFourPoints': 0x40fee0,
}

CASES = [
    ('separated-by-radius', dict(ax=0.0, az=0.0, ar=2.0, ahx=1.0, ahz=1.0, bx=10.0, bz=0.0, br=2.0, bhx=1.0, bhz=1.0)),
    ('within-radius-no-edge-hit', dict(ax=0.0, az=0.0, ar=5.0, ahx=1.0, ahz=1.0, bx=4.0, bz=0.0, br=5.0, bhx=1.0, bhz=1.0)),
    ('overlap-head-on', dict(ax=0.0, az=0.0, avx=10.0, ar=5.0, ahx=2.0, ahz=1.5, bx=3.0, bz=0.5, bvx=-10.0, br=5.0, bhx=2.0, bhz=1.5)),
    ('overlap-corner-oblique', dict(ax=-1.0, az=-0.5, avx=8.0, avz=4.0, aw=0.5, ar=6.0, ahx=2.5, ahz=1.2, bx=2.0, bz=1.0, bvx=-6.0, bvz=-2.0, bw=-0.3, br=6.0, bhx=2.0, bhz=1.5)),
    ('overlap-deep-cross', dict(ax=0.0, az=0.0, avx=12.0, avz=-2.0, ar=6.0, ahx=3.0, ahz=1.0, bx=0.0, bz=0.0, bvx=-5.0, bvz=7.0, br=6.0, bhx=1.0, bhz=3.0)),
]


class PairContactsOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x2000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def _pack_car(self, x=0.0, z=0.0, vx=0.0, vz=0.0, w=0.0, r=5.0, hx=2.0, hz=1.5):
        buf = bytearray(STATE_SIZE)
        struct.pack_into('<d', buf, 0x00, 100.0)
        struct.pack_into('<d', buf, 0x08, 50.0)
        struct.pack_into('<d', buf, 0x10, 0.5)
        struct.pack_into('<d', buf, 0x30, w)
        struct.pack_into('<d', buf, 0x68, x)
        struct.pack_into('<d', buf, 0x70, z)
        struct.pack_into('<d', buf, 0x78, vx)
        struct.pack_into('<d', buf, 0x80, vz)
        struct.pack_into('<d', buf, 0x130, r)
        corners = [(x - hx, z - hz), (x + hx, z - hz), (x + hx, z + hz), (x - hx, z + hz)]
        for i, (cx, cz) in enumerate(corners):
            struct.pack_into('<dd', buf, 0x138 + i * 16, cx, cz)
        return bytes(buf)

    def observe(self, vm, original, ax=0.0, az=0.0, avx=0.0, avz=0.0, aw=0.0, ar=5.0, ahx=2.0, ahz=1.5,
                bx=0.0, bz=0.0, bvx=0.0, bvz=0.0, bw=0.0, br=5.0, bhx=2.0, bhz=1.5):
        vm.reset()
        uc = vm.uc
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x4c4b90, b'\x00' * 64)
        vm.write(0x4c4b50, b'\x00' * 64)
        vm.write(CAR_A, self._pack_car(ax, az, avx, avz, aw, ar, ahx, ahz))
        vm.write(CAR_B, self._pack_car(bx, bz, bvx, bvz, bw, br, bhx, bhz))

        sp = STACK
        vm.write(sp, words(STOP, CAR_A, CAR_B))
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

        rc = uc.reg_read(UC_X86_REG_EAX)
        out_a = bytes(uc.mem_read(CAR_A, STATE_SIZE))
        out_b = bytes(uc.mem_read(CAR_B, STATE_SIZE))
        def snap(b):
            return [round(struct.unpack_from('<d', b, o)[0], 8) for o in (0x30, 0x68, 0x70, 0x78, 0x80, 0x1b8, 0x1c0, 0x1c8)]
        return dict(final=dict(rc=rc, a=snap(out_a), b=snap(out_b)), accesses=[])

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
    oracle = PairContactsOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-pair-contacts-v1', owner, owner, '_Race_FindVehiclePairContacts',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    Race_TransformFourPoints((RaceDynamicsCameraView *)b, 1.0);\n    return 1;',
            '    return 1;',
            '    return 0;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
