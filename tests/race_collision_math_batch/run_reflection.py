"""Differential contract for Race_ReflectVelocityOnNormal (yaw/pitch velocity reflection)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x42a8d0
EXTENT = 298
BODY_HASH = 'ed0f113c41f38ffca0477c06a29889704218c934f134e2b1ec44feb3bc7daee3'
PKT = 0x710000
END = 0x711000


class ReflectionOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(PKT, bytes(END - PKT), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, *, nx=1.0, ny=0.0, nz=0.0, vx=-3.0, vy=1.0, vz=2.0):
        vm.reset()
        uc = vm.uc
        vm.write(PKT, struct.pack('<6d', nx, ny, nz, vx, vy, vz))
        vm.write(STACK, words(STOP, PKT))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(
            final=dict(packet=digest(uc.mem_read(PKT, 48))),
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
    yield 'reflect-pos-x', dict(nx=1.0, ny=0.0, nz=0.0, vx=-3.0, vy=1.0, vz=2.0)
    yield 'no-reflect-away', dict(nx=1.0, ny=0.0, nz=0.0, vx=3.0, vy=1.0, vz=2.0)
    yield 'reflect-zero-perp', dict(nx=1.0, ny=0.0, nz=0.0, vx=0.0, vy=1.5, vz=-2.5)
    yield 'reflect-diagonal-xz', dict(nx=0.6, ny=0.0, nz=0.8, vx=-4.0, vy=0.5, vz=-3.0)
    yield 'reflect-diagonal-3d', dict(nx=0.3, ny=0.7, nz=-0.6, vx=-1.0, vy=-5.0, vz=2.0)
    yield 'reflect-neg-y', dict(nx=0.0, ny=-1.0, nz=0.0, vx=2.0, vy=4.0, vz=-1.0)
    yield 'no-reflect-pos-y', dict(nx=0.0, ny=1.0, nz=0.0, vx=2.0, vy=4.0, vz=-1.0)
    yield 'nan-velocity', dict(nx=1.0, ny=0.0, nz=0.0, vx=float('nan'), vy=1.0, vz=2.0)


if __name__ == '__main__':
    oracle = ReflectionOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-reflection-v1', owner, owner, '_Race_ReflectVelocityOnNormal',
        Path(__file__).with_name('caller_reflection.c'), oracle,
        {'negative': ('rperp = -perp;', '-perp', 'perp')},
        emulated_entry=CANDIDATE, data_targets={},
        targets={}, check_linked_hook=linked_body,
    )
