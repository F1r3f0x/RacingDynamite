"""Run Race_UpdateVehicleObjects with linked Windows objects and retail wheel meshes."""
import io
import random
import struct
import subprocess
import sys

from replay_lisa import ROOT, init_scene, run, words

RACER, PLAYER, GEOMETRY, MESH = 0x1500000, 0x1505000, 0x1506000, 0x1510000
BODY, WHEELS, SHADOW, EXTRA = 0x1507000, 0x1507100, 0x1507200, 0x1507300


def compare(binary, model):
    cpu, _ = init_scene()

    def word(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    run(cpu, 0x446ca0, 51200, 51200, 1500)
    for addr, value in ((0x5daffc, RACER), (0x552ffc, PLAYER), (PLAYER, model),
                        (0x5db02c, BODY), (0x552fbc, WHEELS), (0x552f20, SHADOW),
                        (0x563da4, GEOMETRY), (0x552f70, EXTRA), (0x54f930, 0)):
        cpu.mem_write(addr, words(value))
    base = ROOT/'build/port-assets/data/CARS/CARS'
    rows = list(struct.iter_unpack('<5i', base.with_suffix('.PLC').read_bytes()[4:]))
    raw = base.with_suffix('.MSH').read_bytes()
    assert MESH+len(raw) < 0x1600000
    cpu.mem_write(MESH, raw)

    def part(tag):
        offset, _, x, _, z = next(row for row in rows if row[1] == model*10+tag)
        n = word(MESH+4*offset)
        return MESH+4*offset, x, z, list(struct.iter_unpack('<3i', raw[4*offset+8:4*offset+8+12*n]))

    mesh, bx, bz, vertices = part(0)
    xs, _, zs = zip(*vertices)
    x0, x1, z0, z1 = min(xs), max(xs), min(zs), max(zs)
    corners = (x0, x0, x1, x1, z0, z1, z1, z0)
    cpu.mem_write(RACER+0x2fc, struct.pack('<8d', *(v*1.1 for v in corners)))
    buffers = [(0x603710+8, 48)]
    for j in range(4):
        addr, x, z, points = part(j+1)
        slot = model*4+j
        cpu.mem_write(GEOMETRY+slot*12, words(len(points)))
        cpu.mem_write(0x552e60+slot*4, words(addr))
        cpu.mem_write(0x5533b0+slot*4, words(x-bx))
        cpu.mem_write(0x553300+slot*4, words(z-bz))
        dest = 0x5537d0+j*0x820+8
        cpu.mem_write(dest, b''.join(words(vx+x-bx, vy, vz+z-bz) for vx, vy, vz in points))
        buffers.append((dest, 12*len(points)))
    parts = [BODY, *(WHEELS+32*j for j in range(4))]
    if model == 7:
        parts.append(EXTRA)
    parts.append(SHADOW)
    # The spatial updater only reads the pose and links. Give each object a
    # valid mesh while comparing its separately allocated geometry above.
    ids = {}
    for i, desc in enumerate(parts):
        cpu.mem_write(desc+4, words(25600, 25, 25600))
        run(cpu, 0x446d90, desc, mesh, 0, 0, 0, -1, 0)
        run(cpu, 0x446eb0, desc)
        ids[word(desc)] = i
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
        offsets = (0, 8, 16, 0x120, 0x108, 0xf8, 0x110, 0x584, 0x58c, 0xb0)
        for offset, value in zip(offsets, row, strict=True):
            cpu.mem_write(RACER+offset, struct.pack('<d', value))
        run(cpu, 0x43d540, 0)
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
