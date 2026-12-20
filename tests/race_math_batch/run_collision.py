"""Differential contract for Race_ApplySceneCollisionResponse (collision scene response math)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x40f6f0
EXTENT = 611
BODY_HASH = '0549741a579cd6986c10d51ec3a1a86504dd79f6d196270891f40d96b108a2c0'
SIGN = 0x40ffa0
STATE = 0x710000
STATE_SIZE = 0x200
END = 0x711000
DATA = {
    '_g_raceCollisionSceneRestitution': 0x479338,
    '_g_raceCollisionSceneZero': 0x479340,
    '_g_raceCollisionSceneTwo': 0x479348,
    '_g_raceCollisionSceneHalf': 0x479350,
    '_g_raceCollisionSceneTorqueMaximum': 0x479358,
    '_g_raceCollisionSceneTorqueMinimum': 0x479360,
    '_g_raceCollisionSceneOne': 0x479368,
    '_g_raceCollisionSceneNegativeNudge': 0x479370,
    '_g_raceCollisionScenePositiveNudge': 0x479378,
}
CALLS = {'_Menu_SignDouble': SIGN}


class CollisionMathOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(STATE, bytes(END - STATE), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.on_write, None, begin=STATE, end=STATE + STATE_SIZE - 1)
        return vm

    def on_write(self, uc, kind, addr, size, value, data):
        self.writes.append((addr, size, value & ((1 << (8 * size)) - 1)))

    def observe(self, vm, original, *, mass=1.0, inertia=2.0, rest=0.5, omega=0.0,
                cx=0.0, cz=0.0, vx=0.0, vz=10.0, x=1.0, z=0.0, angle=1.5707963267948966):
        vm.reset()
        uc = vm.uc
        self.writes = []
        buf = bytearray(STATE_SIZE)
        struct.pack_into('<d', buf, 0x00, mass)
        struct.pack_into('<d', buf, 0x08, inertia)
        struct.pack_into('<d', buf, 0x10, rest)
        struct.pack_into('<d', buf, 0x30, omega)
        struct.pack_into('<d', buf, 0x68, cx)
        struct.pack_into('<d', buf, 0x70, cz)
        struct.pack_into('<d', buf, 0x78, vx)
        struct.pack_into('<d', buf, 0x80, vz)
        vm.write(STATE, bytes(buf))
        vm.write(STACK, struct.pack('<II3d', STOP, STATE, x, z, angle))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(
            final=dict(
                ret=uc.reg_read(UC_X86_REG_EAX),
                state=digest(uc.mem_read(STATE, STATE_SIZE)),
            ),
            accesses=self.writes,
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
    yield 'hit-basic', dict(x=1.0, z=1.0, angle=0.0)
    yield 'miss-mismatch', dict(vx=10.0, vz=0.0, x=0.0, z=1.0, angle=0.5)
    yield 'zero-delta-pos', dict(x=0.0, z=0.0, angle=0.3)
    yield 'zero-delta-neg-x', dict(x=-0.0, z=-0.0, angle=0.3)
    yield 'torque-clamp-max', dict(mass=100.0, inertia=1.0, x=10.0, z=1.0, angle=0.0)
    yield 'torque-clamp-min', dict(mass=100.0, inertia=1.0, x=-10.0, z=-1.0, angle=0.0)
    yield 'with-spin', dict(omega=1.5, x=2.0, z=-3.0, vx=-4.0, vz=7.0, angle=0.7)
    yield 'offset-center', dict(cx=5.0, cz=-2.0, x=8.0, z=1.0, vx=2.0, vz=-5.0, angle=2.1)


if __name__ == '__main__':
    oracle = CollisionMathOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'collision-scene-math-v1', owner, owner, '_Race_ApplySceneCollisionResponse',
        Path(__file__).with_name('caller_collision.c'), oracle,
        {'negative': ('return 1;', '1', '0')},
        emulated_entry=CANDIDATE, data_targets=DATA, targets=CALLS,
        check_linked_hook=linked_body,
    )
