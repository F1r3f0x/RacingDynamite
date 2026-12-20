"""Differential contract for Race_ResolveVehiclePairResponse (collision pair response)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x40ec20
EXTENT = 1061
BODY_HASH = 'e31de1b34fc46e0a083c9a94676d56feeb641b5c414a67adbbb2f12eaf465b64'
SIGN_DOUBLE = 0x40ffa0
STATES = 0x710000
END = 0x711000
DATA = {
    '_g_raceCollisionPairZero': 0x479300,
    '_g_raceCollisionPairTwo': 0x479308,
    '_g_raceCollisionPairOne': 0x479310,
    '_g_raceCollisionPairNegativeNudge': 0x479318,
    '_g_raceCollisionPairPositiveNudge': 0x479320,
}
CALLS = {'_Menu_SignDouble': SIGN_DOUBLE}


def make_state(mass=2.0, inertia=4.0, rest=0.5, omega=0.0, px=0.0, pz=0.0, vx=0.0, vz=0.0):
    buf = bytearray(512)
    struct.pack_into('<d', buf, 0x00, mass)
    struct.pack_into('<d', buf, 0x08, inertia)
    struct.pack_into('<d', buf, 0x10, rest)
    struct.pack_into('<d', buf, 0x30, omega)
    struct.pack_into('<d', buf, 0x68, px)
    struct.pack_into('<d', buf, 0x70, pz)
    struct.pack_into('<d', buf, 0x78, vx)
    struct.pack_into('<d', buf, 0x80, vz)
    return bytes(buf)


class PairOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(STATES, bytes(END - STATES), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, *, a=None, b=None, x=0.0, z=0.0, angle=0.0):
        vm.reset()
        uc = vm.uc
        sa = make_state(**(a or dict(px=-1.0, pz=0.0, vx=5.0, vz=3.0)))
        sb = make_state(**(b or dict(px=1.0, pz=0.0, vx=-5.0, vz=-3.0)))
        vm.write(STATES, sa)
        vm.write(STATES + 512, sb)
        args = struct.pack('<II', STATES, STATES + 512) + struct.pack('<ddd', x, z, angle)
        vm.write(STACK, words(STOP) + args)
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults, f'original={original} faults={faults} eip={hex(uc.reg_read(UC_X86_REG_EIP))}'
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(
            final=dict(
                ret=uc.reg_read(UC_X86_REG_EAX),
                a=digest(uc.mem_read(STATES, 512)),
                b=digest(uc.mem_read(STATES + 512, 512)),
            ),
            accesses=[],
        )

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in fixtures():
            orig = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


def fixtures():
    yield 'head-on-active', dict()
    yield 'separating-skip', dict(a=dict(px=-1.0, vx=-5.0), b=dict(px=1.0, vx=5.0))
    yield 'zero-offset-a', dict(a=dict(px=0.0, pz=0.0, vx=2.0, vz=1.0), b=dict(px=1.0, pz=0.0, vx=-2.0, vz=-1.0))
    yield 'zero-offset-b', dict(a=dict(px=-1.0, pz=0.0, vx=2.0, vz=1.0), b=dict(px=0.0, pz=0.0, vx=-2.0, vz=-1.0))
    yield 'angled-spin', dict(a=dict(px=-2.0, pz=1.0, vx=4.0, vz=-1.0, omega=0.5, mass=3.0, inertia=6.0, rest=0.8), b=dict(px=1.5, pz=-1.0, vx=-3.0, vz=2.0, omega=-0.4, mass=1.5, inertia=3.0, rest=0.6), x=0.25, z=-0.5, angle=0.6)


if __name__ == '__main__':
    oracle = PairOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-collision-pair-v1', owner, owner, '_Race_ResolveVehiclePairResponse',
        Path(__file__).with_name('caller_pair.c'), oracle,
        {'negative': ('return 1;', 'return 1;', 'return 0;')},
        emulated_entry=CANDIDATE, data_targets=DATA,
        targets=CALLS, check_linked_hook=linked_body,
    )
