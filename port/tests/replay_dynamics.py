"""Compare successive portable vehicle steps to IGN_WIN.EXE."""
import math
import random
import struct
import subprocess
import sys

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_FPCW
from replay_road import ROOT, STACK, STOP, load_target, pefile

sys.path.insert(0, str(ROOT / "tests"))
from race_collision_integrate.run import CASES, DOUBLE_FIELDS, ENTRY, OUT_DOUBLES


def cases():
    yield from CASES
    u = random.Random(0xe6b0).uniform
    for i in range(96):
        yield f'road-{i}', dict(airborne=int(i % 3 == 0), gs=(1, 4)[i % 2],
                                mass=u(700, 2000), inertia=8000, heading=u(-3, 3),
                                front_length=u(.9, 2), rear_length=u(.9, 2),
                                yaw_rate=u(-2, 2), x=u(-800, 800), z=u(-800, 800),
                                vx=u(-45, 45), vz=u(-45, 45), steering=u(-.5, .5),
                                pitch=u(-.3, .3), roll=u(-.3, .3), tc=u(.1, 5),
                                rc=u(.1, 5), drift=int(i % 3 == 1), ef=u(-30000, 80000))


def main():
    _, raw = load_target(ROOT)
    pe = pefile.PE(data=raw)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x40000)
    state = 0x920000
    inputs, expected = [], []
    frames = 72
    for name, params in cases():
        values = dict(mass=120, inertia=60, front_length=1.5, rear_length=1.5)
        values.update(params)
        buf = bytearray(0x1d0)
        row = [frames, params["airborne"], params["gs"]]
        for key, offset in DOUBLE_FIELDS.items():
            row.append(values.get(key, 0))
            struct.pack_into("<d", buf, offset, row[-1])
        row.append(values.get("drift", 0))
        struct.pack_into("<i", buf, 0xd4, row[-1])
        # Drifting can inherit a nonzero lateral component from the last grip step.
        row.append(1.25)
        struct.pack_into("<d", buf, 0xa0, row[-1])
        inputs.append(" ".join(map(str, row)))
        cpu.mem_write(state, bytes(buf))
        for tick in range(frames):
            cpu.mem_write(STACK, struct.pack("<IIid", STOP, state, *row[1:3]))
            cpu.reg_write(UC_X86_REG_ESP, STACK)
            cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
            cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
            cpu.emu_start(ENTRY, STOP, count=50000)
            assert cpu.reg_read(UC_X86_REG_EIP) == STOP
            out = cpu.mem_read(state, len(buf))
            ref = [struct.unpack_from("<d", out, off)[0] for off in OUT_DOUBLES]
            ref.append(struct.unpack_from("<i", out, 0xa8)[0])
            expected.append((name, tick, ref))

    lines = subprocess.check_output([ROOT / "port/build-san/rd_dynamics_tests", "--dump"],
                                    input="\n".join(inputs), text=True).splitlines()
    worst = 0
    for (name, tick, ref), line in zip(expected, lines, strict=True):
        for off, a, b in zip([*OUT_DOUBLES, 0xa8], ref, map(float, line.split()), strict=True):
            if not math.isclose(a, b, abs_tol=1e-9, rel_tol=1e-12):
                raise AssertionError((name, tick, hex(off), a, b))
            worst = max(worst, abs(a-b))
    print(f"{len(lines)} Windows dynamics steps matched, max absolute error {worst:.3g}")


if __name__ == "__main__":
    main()
