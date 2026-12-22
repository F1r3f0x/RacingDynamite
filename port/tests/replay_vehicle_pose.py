"""Run Race_UpdateVehicleObjects with linked Windows objects and retail wheel meshes."""
import io
import random
import struct
import subprocess
import sys

from replay_lisa import ROOT, init_scene, run, words
from replay_vehicles import RACERS, setup_vehicle_memory

BODY, WHEELS, SHADOW, EXTRA = 0x1507000, 0x1507100, 0x1507500, 0x1507600


def bind_vehicle(cpu, model, count=1, remote=()):
    # Run the original vehicle setup before binding its normalized body,
    # translated wheel meshes, model 7 attachment and projected shadow.
    cpu.mem_write(0x552d80, words(65535))
    cpu.mem_write(0x552f5c, words(65535))
    read = setup_vehicle_memory(cpu, (count, 3, 1, model, 0, 0, 0, 0.), 0x27f)
    assert read(0x5daffc) == RACERS
    for addr, value in ((0x5db02c, BODY), (0x552fbc, WHEELS), (0x552f20, SHADOW),
                        (0x552f70, EXTRA), (0x54f930, 0)):
        cpu.mem_write(addr, words(value))
    names = 0x1507800
    cpu.mem_write(0x553788, words(names))
    bindings, buffers = [], []
    for i in range(count):
        car = read(read(0x552ffc) + 76*i)
        shadow = 0x603710 + 120*i
        buffers.append((shadow+8, 48))
        bindings.append((BODY+32*i, read(0x5db000+4*car), 1, 100+i))
        for j in range(4*i, 4*i+4):
            mesh = 0x5537d0+j*0x820
            bindings.append((WHEELS+32*j, mesh, 1, 210))
            buffers.append((mesh+8, 12*read(mesh)))
        if car == 7:
            bindings.append((EXTRA+32*i, 0x527f80+200*i, 2, 200))
        bindings.append((SHADOW+32*i, shadow, 0, 200))
        if i in remote:
            cpu.mem_write(read(0x552ffc)+76*i+4, words(2))
            mesh = 0x1508000+60*i
            cpu.mem_write(mesh, words(1, 1, 0, -100, 0, 8, 0, i*0x1800, 0, i*0x1800+0x1700,
                                      0x900, 0, 0x18000, 0x16666))
            bindings.append((names+32*i, mesh, 8, 200))
    for desc, source, sheet, tag in bindings:
        cpu.mem_write(desc+4, words(25600, 25, 25600))
        run(cpu, 0x446d90, desc, source, sheet, tag, 0, 100 if sheet == 8 else -1, 0)
        run(cpu, 0x446eb0, desc)
    return [b[0] for b in bindings], buffers


def update_vehicle(cpu, row, index=0):
    offsets = (0, 8, 16, 0x120, 0x108, 0xf8, 0x110, 0x584, 0x58c, 0xb0)
    for offset, value in zip(offsets, row, strict=True):
        cpu.mem_write(RACERS+index*0x484c+offset, struct.pack('<d', value))
    run(cpu, 0x43d540, index)


def compare(binary, model):
    cpu, _ = init_scene()

    def word(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    run(cpu, 0x446ca0, 51200, 51200, 1500)
    parts, buffers = bind_vehicle(cpu, model)
    ids = {word(desc): i for i, desc in enumerate(parts)}
    rng = random.Random(372+model)
    rows = []
    for i in range(128):
        x = (0, 1, 255, 256, 257, 49999, 50000, 50001)[i%8] if i < 32 else 25520+i*9.25
        z = 50000-x if i < 32 and x <= 50000 else 26000-i*4.75
        ground = (-2501, -2500, 2500, 2501, 0, -0.75, 57.5)[i%7]
        y = ground + (-32, 0, 1, 225.5)[i//8%4]
        rows.append((x, y, z, ground, *(rng.randint(-3200, 3200)/512 for _ in range(3)),
                     i-60.5, 3599-i, rng.randint(-45, 45)))
    data = str(model)+'\n'+''.join(' '.join(map(str, row))+'\n' for row in rows)
    stream = io.BytesIO(subprocess.check_output([binary, '0', '--poses'], input=data.encode()))
    for row in rows:
        update_vehicle(cpu, row)
        actual = list(map(int, stream.readline().split()))
        expected = []
        for desc in parts:
            obj = word(desc)
            pose = struct.unpack('<6i', cpu.mem_read(desc+4, 24))
            assert cpu.mem_read(obj+12, 18) == struct.pack('<3i3H', *pose[:3], *(a & 65535 for a in pose[3:]))
            expected.extend((*pose, ids.get(word(obj+38), -1)))
        assert actual == expected, (model, row, actual, expected)
        for addr, size in buffers:
            assert stream.read(size) == cpu.mem_read(addr, size), (model, row, hex(addr))
    assert not stream.read()
    return len(rows)


if __name__ == '__main__':
    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT/'port/build-san/rd_scene_tests'
    total = sum(compare(binary, model) for model in range(11))
    print(f'Matched {total} Windows vehicle updates, grid links, shadows and wheels across 11 models.')
