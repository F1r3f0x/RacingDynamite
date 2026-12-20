"""Differential contract for Race_FindPolygonEdgeContacts (race.c 2D polygon-edge contacts)."""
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

ENTRY = 0x4295e0
EXTENT = 1065
BODY_HASH = '56f3942b64a63071971e7dc30ac8ae11d3cab31e3d13c53e2eae4adb128fd012'

HEAP = 0x760000
POLY_A = 0x760000
POLY_B = 0x760400
END = 0x761000

DATA = {
    '_g_raceCollisionAngle': 0x54f90c,
    '_g_raceCollisionCenterX': 0x563c0c,
    '_g_raceCollisionCenterZ': 0x601690,
    '_g_raceCollisionContactX': 0x4cd828,
    '_g_raceCollisionContactZ': 0x4cd808,
    '_g_raceCollisionParallelZero': 0x479e68,
}
CALLS = {
    '_Math_SignDouble': 0x4461d0,
    '__ftol': FTOL,
}

SQ_A = [(0.0, 0.0), (4.0, 0.0), (4.0, 4.0), (0.0, 4.0)]
SQ_B = [(2.0, 2.0), (6.0, 2.0), (6.0, 6.0), (2.0, 6.0)]
SQ_FAR = [(10.0, 10.0), (14.0, 10.0), (14.0, 14.0), (10.0, 14.0)]
SQ_CROSS = [(-1.0, 1.0), (5.0, 1.0), (5.0, 3.0), (-1.0, 3.0)]
STAR_A = [(0.0, 2.0), (6.0, 2.0), (6.0, 3.0), (0.0, 3.0)]
STAR_B = [(1.0, 0.0), (2.0, 0.0), (2.0, 5.0), (1.0, 5.0), (3.0, 5.0), (3.0, 0.0), (4.0, 0.0), (4.0, 5.0)]

CASES = [
    ('empty-a', dict(a=[], b=SQ_B)),
    ('empty-b', dict(a=SQ_A, b=[])),
    ('disjoint', dict(a=SQ_A, b=SQ_FAR)),
    ('overlap-2-contacts', dict(a=SQ_A, b=SQ_B)),
    ('cross-4-contacts', dict(a=SQ_A, b=SQ_CROSS)),
    ('overflow-gt-8', dict(a=STAR_A, b=STAR_B)),
]


class PolygonContactsOracle:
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

    def observe(self, vm, original, a, b):
        vm.reset()
        uc = vm.uc
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x4cd828, b'\x00' * 32)
        vm.write(0x4cd808, b'\x00' * 32)
        vm.write(0x563c0c, words(0))
        vm.write(0x601690, words(0))
        vm.write(0x54f90c, words(0))
        if a:
            vm.write(POLY_A, b''.join(struct.pack('<ff', x, z) for x, z in a))
        if b:
            vm.write(POLY_B, b''.join(struct.pack('<ff', x, z) for x, z in b))

        sp = STACK
        vm.write(sp, words(STOP, POLY_A, len(a), POLY_B, len(b)))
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
        cx = struct.unpack('<f', bytes(uc.mem_read(0x563c0c, 4)))[0]
        cz = struct.unpack('<f', bytes(uc.mem_read(0x601690, 4)))[0]
        ang = struct.unpack('<f', bytes(uc.mem_read(0x54f90c, 4)))[0]
        xs = list(struct.unpack('<8f', bytes(uc.mem_read(0x4cd828, 32))))
        zs = list(struct.unpack('<8f', bytes(uc.mem_read(0x4cd808, 32))))
        return dict(final=dict(rc=rc, cx=cx, cz=cz, ang=ang, xs=xs, zs=zs), accesses=[])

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
    oracle = PolygonContactsOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-polygon-contacts-v1', owner, owner, '_Race_FindPolygonEdgeContacts',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    return 1;',
            'return 1;',
            'return 0;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
