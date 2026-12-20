"""Differential contract for Race_IntegrateVehicleDynamics (race.c vehicle dynamics integration)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x40e6b0
EXTENT = 1388
BODY_HASH = '4aefa4166724f97117a439e604ff628dbea63ec84b846607d858cc0610b2a871'

HEAP = 0x760000
STATE = 0x760000
STATE_SIZE = 0x1d0
END = 0x761000

DATA = {
    '_g_raceCollisionGravity': 0x4792c8,
    '_g_raceCollisionGripTurn': 0x4792d0,
    '_g_raceCollisionDriftScale': 0x4792e0,
    '_g_raceCollisionDriftTurn': 0x4792e8,
    '_g_raceCollisionStep': 0x4792f0,
    '_g_raceCollisionQuarterTurn': 0x4792f8,
}

CASES = [
    ('airborne-step', dict(airborne=1, gs=1.0, heading=0.5, yaw_rate=1.2, x=10.0, z=20.0, vx=12.0, vz=-4.0, pitch=0.1, roll=-0.05, tf=99.0, rf=55.0)),
    ('ground-grip-accel', dict(airborne=0, gs=1.0, heading=0.3, yaw_rate=0.05, x=1.0, z=2.0, vx=15.0, vz=3.0, steering=0.25, pitch=0.08, roll=-0.04, tc=0.9, rc=0.6, drift=0, ef=200.0)),
    ('ground-grip-traction-limited', dict(airborne=0, gs=1.0, heading=0.2, yaw_rate=0.0, x=0.0, z=0.0, vx=10.0, vz=-5.0, steering=-0.35, pitch=-0.06, roll=0.07, tc=0.8, rc=0.5, drift=0, ef=5000.0)),
    ('ground-grip-yaw-clamp-pos', dict(airborne=0, gs=1.0, heading=0.0, yaw_rate=-2.0, x=0.0, z=0.0, vx=20.0, vz=0.0, steering=0.6, pitch=0.0, roll=0.0, tc=0.5, rc=0.3, drift=0, ef=100.0)),
    ('ground-grip-yaw-clamp-neg', dict(airborne=0, gs=1.0, heading=0.0, yaw_rate=2.0, x=0.0, z=0.0, vx=20.0, vz=0.0, steering=-0.6, pitch=0.0, roll=0.0, tc=0.5, rc=0.3, drift=0, ef=100.0)),
    ('ground-grip-small-lat-vel', dict(airborne=0, gs=1.0, heading=0.0, yaw_rate=0.0, x=0.0, z=0.0, vx=10.0, vz=0.01, steering=0.0, pitch=0.0, roll=0.0, tc=0.8, rc=0.9, drift=0, ef=50.0)),
    ('ground-drift-moving', dict(airborne=0, gs=1.2, heading=0.8, yaw_rate=0.1, x=5.0, z=-3.0, vx=8.0, vz=6.0, pitch=0.05, roll=0.04, tc=0.6, rc=0.4, drift=1, ef=300.0)),
    ('ground-drift-stationary', dict(airborne=0, gs=1.0, heading=1.1, yaw_rate=0.5, x=0.0, z=0.0, vx=0.0, vz=0.0, pitch=0.0, roll=0.0, tc=0.6, rc=0.4, drift=1, ef=0.0)),
    ('ground-drift-drag-clamp', dict(airborne=0, gs=0.5, heading=0.4, yaw_rate=0.0, x=0.0, z=0.0, vx=0.01, vz=0.02, pitch=0.0, roll=0.0, tc=0.9, rc=1.5, drift=1, ef=0.0)),
]

DOUBLE_FIELDS = {
    'mass': 0x00, 'inertia': 0x08, 'restitution': 0x10,
    'front_length': 0x18, 'rear_length': 0x20, 'heading': 0x28, 'yaw_rate': 0x30,
    'x': 0x68, 'z': 0x70, 'vx': 0x78, 'vz': 0x80,
    'tf': 0xe0, 'rf': 0xe8,
    'steering': 0xac, 'pitch': 0xb4, 'roll': 0xbc,
    'tc': 0xc4, 'rc': 0xcc, 'ef': 0xd8,
}
INT_FIELDS = {'drift': 0xd4}
OUT_DOUBLES = [0x28, 0x30, 0x68, 0x70, 0x78, 0x80, 0x98, 0xa0, 0xe0, 0xe8]


class CollisionIntegrateOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.data = dict(DATA)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x2000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, airborne=0, gs=1.0, mass=120.0, inertia=60.0,
                front_length=1.5, rear_length=1.5, **kw):
        vm.reset()
        uc = vm.uc
        buf = bytearray(STATE_SIZE)
        vals = dict(mass=mass, inertia=inertia, front_length=front_length, rear_length=rear_length, **kw)
        for name, off in DOUBLE_FIELDS.items():
            if name in vals:
                struct.pack_into('<d', buf, off, vals[name])
        for name, off in INT_FIELDS.items():
            if name in vals:
                struct.pack_into('<i', buf, off, vals[name])
        vm.write(STATE, bytes(buf))

        sp = STACK
        vm.write(sp, words(STOP, STATE, airborne) + struct.pack('<d', gs))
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

        out = bytes(uc.mem_read(STATE, STATE_SIZE))
        doubles = [round(struct.unpack_from('<d', out, off)[0], 10) for off in OUT_DOUBLES]
        tl = struct.unpack_from('<i', out, 0xa8)[0]
        return dict(final=dict(doubles=doubles, tl=tl), accesses=[])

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
    oracle = CollisionIntegrateOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-collision-integrate-v1', owner, owner, '_Race_IntegrateVehicleDynamics',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            'state->x += cos(atan(cos_h * tan_pitch + sin_h * tan_roll)) * state->vx * g_raceCollisionStep;',
            'state->x +=',
            'state->x -=',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data,
        check_linked_hook=linked_body,
    )
