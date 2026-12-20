"""Differential contract for Race_ClampBodyAcceleration (body acceleration projection)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x423f70
EXTENT = 825
BODY_HASH = 'af54f42035eadae2d602f17b29a8d23423813a100afe41197e8a869636c2fc2e'
RACERS = 0x710000
PLAYERS = 0x718000
END = 0x71a000
PROJ = 0x527f94
DATA = {
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_raceBodyAccelerationMaximum': 0x479bb8,
    '_g_raceBodyAccelerationMinimum': 0x479bc0,
    '_g_raceBodyInnerProjection': 0x479be0,
    '_g_raceBodyLateralScale': 0x479bd0,
    '_g_raceBodyLongitudinalScale': 0x479bd8,
    '_g_raceBodyOuterProjection': 0x479bf8,
    '_g_raceBodyProjection': PROJ,
    '_g_raceBodyProjectionX': 0x479be8,
    '_g_raceBodyProjectionY': 0x479bf0,
    '_g_raceBodyTurn': 0x479bc8,
    '_g_raceProjectionHeight552F5C': 0x552f5c,
    '_g_raceProjectionWidth552D80': 0x552d80,
}
CALLS = {'__ftol': FTOL}


class BodyProjectionOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(RACERS, bytes(END - RACERS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, *, index=0, ptype=7, vx=1.0, px=0.0, vz=-1.0, pz=0.0,
                b8=0.0, c0=0.0, c8=0.9, d0=0.8, d8=10.0, e0=10.0, heading=0.0, w=6, h=4):
        vm.reset()
        uc = vm.uc
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x552d80, words(w))
        vm.write(0x552f5c, words(h))
        vm.write(PROJ, bytes(400))
        vm.write(RACERS, bytes(18508 * 2))
        vm.write(PLAYERS, bytes(76 * 2))
        vm.write(PLAYERS + index * 76, words(ptype))
        r = RACERS + index * 18508
        vm.write(r + 0x18, struct.pack('<d', vx))
        vm.write(r + 0x30, struct.pack('<d', px))
        vm.write(r + 0x28, struct.pack('<d', vz))
        vm.write(r + 0x40, struct.pack('<d', pz))
        vm.write(r + 0xb8, struct.pack('<d', b8))
        vm.write(r + 0xc0, struct.pack('<d', c0))
        vm.write(r + 0xc8, struct.pack('<d', c8))
        vm.write(r + 0xd0, struct.pack('<d', d0))
        vm.write(r + 0xd8, struct.pack('<d', d8))
        vm.write(r + 0xe0, struct.pack('<d', e0))
        vm.write(r + 0xf8, struct.pack('<d', heading))
        vm.write(STACK, words(STOP, index))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(
            final=dict(
                racers=digest(uc.mem_read(RACERS, 18508 * 2)),
                proj=digest(uc.mem_read(PROJ, 400)),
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
    yield 'player7-clamp-both', dict()
    yield 'player7-unclamped', dict(vx=0.2, vz=-0.1, heading=0.5)
    yield 'player7-limit-clamp', dict(vx=0.5, vz=0.5, d8=0.5, e0=0.4, c8=1.0, d0=1.0)
    yield 'player7-neg-limit-clamp', dict(vx=-0.5, vz=-0.5, d8=0.5, e0=0.4, c8=1.0, d0=1.0)
    yield 'non-player7', dict(ptype=3, vx=0.3, vz=0.4, heading=1.2)
    yield 'racer-1-player7', dict(index=1, ptype=7, vx=-0.25, vz=0.35, heading=2.0, w=8, h=5)
    yield 'nan-input', dict(vx=float('nan'), vz=float('nan'))


if __name__ == '__main__':
    oracle = BodyProjectionOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-body-projection-v1', owner, owner, '_Race_ClampBodyAcceleration',
        Path(__file__).with_name('caller_body.c'), oracle,
        {'negative': ('proj[28] = g_raceProjectionWidth552D80 * 50;', '* 50', '* 49')},
        emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
        targets=CALLS, check_linked_hook=linked_body,
    )
