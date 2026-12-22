"""Run the original obstacle parent and its collision math against native track ray hits."""
import math
import struct
import subprocess

from replay_checkpoints import BINARY, CheckpointParentOracle
from race_checkpoint_parent.run import (CAMS, CPS, DESCS, ENTRY, GROUND, RACERS, STACK, STOP,
                                        execute_reusable, words)
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG


def compare(oracle, course):
    rows = subprocess.check_output([BINARY, str(course), '--obstacles'], text=True).splitlines()
    if not rows:
        assert course == 3
        return
    lo, hi, left, right = (1.1 * int(n) for n in rows.pop(0).split())
    vm = oracle.engine(None)
    cpu = vm.uc
    # External services only. Keep the real RNG, polygon, impulse and reflection calls.
    for name in ('_Race_PlaySpatialSound', '_Lisa_UpdateObjectSpatialGrid', '_Race_PublishSceneryParticle'):
        cpu.mem_write(oracle.calls[name], b'\x31\xc0\xc3')
    cpu.mem_write(oracle.calls['_Menu_RaycastSpatialGrid'], b'\xb8' + words(GROUND) + b'\xc3')
    for address, value in ((0x54f954, 1), (0x54f904, CPS), (0x5daffc, RACERS),
                           (0x563d54, CAMS), (0x54f908, DESCS)):
        cpu.mem_write(address, words(value))
    hits = settled = steps = misses = 0
    for line in rows:
        fields = line.split()
        if fields[0] == 'start':
            (rx, ry, rz, x, z, mass, inertia, y, heading, wreck, water, roll,
             vx, vz, angular, previous, speed) = map(float, fields[1:])
            cpu.mem_write(CPS, bytes(152))
            cpu.mem_write(CPS + 12, struct.pack('<3d', x, y, z))
            cpu.mem_write(CPS + 108, struct.pack('<3d3f', vx, vz, angular, mass, inertia, previous))
            cpu.mem_write(RACERS, struct.pack('<3d', rx, ry, rz))
            cpu.mem_write(RACERS + 0xf8, struct.pack('<d', heading))
            cpu.mem_write(RACERS + 0x354, struct.pack('<3i', int(wreck), int(water), int(roll)))
            cpu.mem_write(RACERS + 0x2fc, struct.pack('<8d', lo, lo, hi, hi, left, right, right, left))
            cpu.mem_write(RACERS + 0x634, struct.pack('<3f2d', 10, 4000, 0, speed, 0))
            cpu.mem_write(CAMS + 0x30, bytes(8))
            cpu.mem_write(0x6192f0, words(1))
            cpu.mem_write(0x4bb08c, words(12345))
            tick = 0
            continue
        cpu.mem_write(GROUND, struct.pack('<13i', *map(int, fields[:13])))
        cpu.mem_write(STACK, words(STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        assert not execute_reusable(cpu, ENTRY, STOP)
        cpu.mem_write(0x6192f0, words(0))
        active, = struct.unpack('<i', cpu.mem_read(CPS + 8, 4))
        yaw, = struct.unpack('<d', cpu.mem_read(CAMS + 0x30, 8))
        impact, = struct.unpack('<f', cpu.mem_read(RACERS + 0x63c, 4))
        pos = struct.unpack('<12d', cpu.mem_read(CPS + 12, 96))
        spin, = struct.unpack('<d', cpu.mem_read(CPS + 124, 8))
        force, = struct.unpack('<f', cpu.mem_read(CPS + 140, 4))
        impulse = struct.unpack('<2d', cpu.mem_read(CPS + 108, 16))
        seed, = struct.unpack('<I', cpu.mem_read(0x4bb08c, 4))
        expected = (active, yaw, impact, *pos, spin, force, *impulse, seed)
        for i, (actual, target) in enumerate(zip(map(float, fields[13:]), expected, strict=True)):
            assert math.isclose(actual, target, rel_tol=1e-10, abs_tol=1e-8), (
                course, x, z, tick, i, actual, target)
        if not tick:
            assert active == (not (wreck or water or roll) and ry == y and speed > 0)
            misses += not active
        hits += tick == 0 and active
        settled += tick > 0 and not active
        steps += 1
        tick += 1
    count = (22, 17, 24, 0, 23, 9, 53)[course]
    assert (hits, misses) == (4 * count, 5 * count)
    print(course, hits, 'hits', misses, 'misses', settled, 'settled', steps, 'ticks')


if __name__ == '__main__':
    original = CheckpointParentOracle()
    for course in range(7):
        compare(original, course)
