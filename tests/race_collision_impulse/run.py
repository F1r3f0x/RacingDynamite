"""Differential contract for Race_SolveCollisionImpulse (race.c 2D rigid-body impulse solver)."""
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

ENTRY = 0x4292c0
EXTENT = 791
BODY_HASH = 'cadd2364c7d7cc716eb32cbbf79608a953083d649f026426ce51d9838e9817ef'

HEAP = 0x760000
BODY_A = 0x760000
BODY_B = 0x760100
END = 0x761000

DATA = {
    '_g_raceCollisionAngle': 0x54f90c,
    '_g_raceCollisionCenterX': 0x563c0c,
    '_g_raceCollisionCenterZ': 0x601690,
    '_g_raceImpulseOne': 0x479e58,
    '_g_raceImpulseRestitution': 0x479e60,
}
CALLS = {
    '_Race_CollisionFloatSignBits': 0x429a10,
    '__ftol': FTOL,
}

CASES = [
    ('head-on-approach', dict(ax=0.0, az=0.0, avx=10.0, avz=0.0, aw=0.0, bx=2.0, bz=0.0, bvx=-10.0, bvz=0.0, bw=0.0, cx=1.0, cz=0.0, ang=1.5707963267949)),
    ('separating-no-impulse', dict(ax=0.0, az=0.0, avx=-10.0, avz=0.0, aw=0.0, bx=2.0, bz=0.0, bvx=10.0, bvz=0.0, bw=0.0, cx=1.0, cz=0.0, ang=1.5707963267949)),
    ('oblique-with-spin', dict(ax=0.0, az=0.5, avx=8.0, avz=3.0, aw=1.2, bx=2.5, bz=-0.5, bvx=-4.0, bvz=-2.0, bw=-0.8, cx=1.2, cz=0.0, ang=0.9)),
    ('asymmetric-mass', dict(ax=-1.0, az=0.0, avx=15.0, avz=1.0, aw=0.0, am=300.0, ai=80.0, bx=1.0, bz=0.2, bvx=2.0, bvz=-1.0, bw=0.0, bm=50.0, bi=20.0, cx=0.0, cz=0.1, ang=1.4)),
]


class CollisionImpulseOracle:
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
                              candidate_size=0x2000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, ax=0.0, az=0.0, avx=0.0, avz=0.0, aw=0.0, am=100.0, ai=50.0,
                bx=0.0, bz=0.0, bvx=0.0, bvz=0.0, bw=0.0, bm=100.0, bi=50.0,
                cx=0.0, cz=0.0, ang=0.0):
        vm.reset()
        uc = vm.uc
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x563c0c, struct.pack('<f', cx))
        vm.write(0x601690, struct.pack('<f', cz))
        vm.write(0x54f90c, struct.pack('<f', ang))
        vm.write(BODY_A, struct.pack('<5d3f', ax, az, avx, avz, aw, am, ai, 0.0))
        vm.write(BODY_B, struct.pack('<5d3f', bx, bz, bvx, bvz, bw, bm, bi, 0.0))

        sp = STACK
        vm.write(sp, words(STOP, BODY_A, BODY_B))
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
        ba = list(struct.unpack('<5d3f', bytes(uc.mem_read(BODY_A, 52))))
        bb = list(struct.unpack('<5d3f', bytes(uc.mem_read(BODY_B, 52))))
        return dict(final=dict(rc=rc, ba=[round(x, 6) for x in ba], bb=[round(x, 6) for x in bb]),
                    accesses=[])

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
    oracle = CollisionImpulseOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-collision-impulse-v1', owner, owner, '_Race_SolveCollisionImpulse',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    return 1;',
            'return 1;',
            'return 0;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
