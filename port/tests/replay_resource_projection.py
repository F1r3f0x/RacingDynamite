"""Compare fixed angles, rotations and projected coordinates with Windows."""
from random import Random
import struct
import subprocess

from replay_lisa import (ROOT, UC_X86_REG_EAX, UC_X86_REG_FPCW, load_target,
                         machine, pefile, run, words)
from replay_primitives import BINARY

CURSOR, OUT = 0x5203c8, 0x980000
MATRIX, POINT, OFFSET, XYZ, MESH, LENS = range(0x981000, 0x987000, 0x1000)


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.reg_write(UC_X86_REG_FPCW, 0x027f)
    run(cpu, 0x460740)
    expected = bytearray(cpu.mem_read(0x51bb60, 4096*4))
    cpu.mem_write(MESH, words(4, XYZ))
    request = bytearray()
    rng = Random(45880)
    angles = [(v,)*6 for v in (0, 1, 0xfffff, 0x40000000, 0x80000000, 0xffffffff)]
    angles.extend(tuple(rng.getrandbits(32) for _ in range(6)) for _ in range(512))
    for a in angles:
        request.extend(words(*a))
        for pc in (0x460780, 0x4607a0):
            run(cpu, pc, a[0])
            expected.extend(words(cpu.reg_read(UC_X86_REG_EAX)))
        for pc, phases in ((0x45ea20, a[:3]), (0x45eb40, a)):
            run(cpu, pc, MATRIX, *phases)
            expected.extend(cpu.mem_read(MATRIX, 36))
        for ptr in (POINT, OFFSET):
            data = struct.pack('<3d', *(rng.uniform(-500, 500) for _ in range(3)))
            request.extend(data)
            cpu.mem_write(ptr, data)
        run(cpu, 0x45efa0, POINT, MATRIX, OUT, OFFSET)
        expected.extend(cpu.mem_read(OUT, 24))
        xyz = struct.pack('<12f', 0, 0, 0, 1, -2, 1e-10, *(rng.uniform(-1e4, 1e4) for _ in range(6)))
        lens = struct.pack('<ffii', -341.25, 500, 320, -240)
        request.extend(xyz + lens)
        cpu.mem_write(XYZ, xyz)
        cpu.mem_write(LENS+40, lens)
        cpu.mem_write(CURSOR, words(OUT))
        run(cpu, 0x45eea0, MESH, LENS, MATRIX, 0, 0, 0, 0)
        assert cpu.mem_read(CURSOR, 4) == words(OUT+48)
        expected.extend(cpu.mem_read(OUT, 48))
    actual = subprocess.check_output([BINARY, '--projection'], input=request)
    assert len(actual) == len(expected)
    for i in range(0, len(expected), 4):
        case, offset = divmod(i-16384, 152)
        assert actual[i:i+4] == expected[i:i+4], (i, case, offset, actual[i:i+4].hex(), expected[i:i+4].hex())
    print(f'Matched 4096 sine entries and {len(angles)} Windows rotation and projection cases.')


if __name__ == '__main__':
    main()
