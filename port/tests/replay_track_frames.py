"""Compare Windows visibility, draw order and indexed pixels for retail track placements."""
import io
import random
import struct
import subprocess
import sys

import replay_lisa as lisa
from replay_lisa import run, words

MODELS, MESH, CONTEXT = 0x1501000, 0x1510000, 0x498730


def matrices(binary, precision):
    cpu, camera = lisa.init_scene(precision)
    rng = random.Random(104)
    rotations = [(pitch, yaw, 0) for pitch in range(0, 3600, 100) for yaw in range(0, 3600, 100)]
    rotations += [tuple(rng.randrange(-28800, 28801)/8 for _ in range(3)) for _ in range(4096)]
    data = ''.join(' '.join(map(str, row))+'\n' for row in rotations)
    raw = subprocess.check_output([binary, '--visibility-matrix'], input=data.encode())
    assert len(raw) == len(rotations)*36
    for i, angles in enumerate(rotations):
        cpu.mem_write(camera+24, struct.pack('<3d', *angles))
        run(cpu, 0x44b340, MODELS)
        expected = cpu.mem_read(MODELS, 36)
        actual = raw[i*36:(i+1)*36]
        assert expected == actual, (angles, struct.unpack('<9i', expected), struct.unpack('<9i', actual))
    print(f'Matched {len(rotations)} visibility matrices at {precision:#06x}.')


def split_views():
    from replay_video_modes import rectangles, SceneOracle, ViewportOracle, ENTRY, PLAYERS, CAM, UC_HOOK_CODE
    from race_viewport_main.run import SEG, DATA

    scene = SceneOracle(lisa.ROOT)
    oracle = ViewportOracle()
    vm = oracle.engine(None)

    def configure(cpu, address, length, data):
        cpu.mem_write(DATA['_g_gameWidth'], words(320))
        cpu.mem_write(DATA['_g_gameHeight'], words(200))
        cpu.mem_write(SEG, words(1, 0, 0, 2, 0, 0))
        for i, rect in enumerate(views):
            cpu.mem_write(PLAYERS+i*76+44, words(*rect))

    def capture(cpu, address, length, data):
        region, = struct.unpack('<i', cpu.mem_read(DATA['_g_lisaVisibilityRegion'], 4))
        center, = struct.unpack('<i', cpu.mem_read(CAM+156, 4))
        passes.append((region, center, bytes(cpu.mem_read(CONTEXT+16, 16))))

    vm.uc.hook_add(UC_HOOK_CODE, configure, begin=ENTRY, end=ENTRY)
    vm.uc.hook_add(UC_HOOK_CODE, capture, begin=0x4466d0, end=0x4466d0)
    result = {}
    for size in range(4):
        views = rectangles(scene, 320, 200, 1, size)
        for timer in (119.5, 120, 121):
            passes = []
            oracle.observe(vm, True, sec=1, split=1, n_racers=2, timer=timer, delta=0.0)
            assert len(passes) == 2
            result[size, timer] = passes
    return result


def compare(binary, track, layouts):
    cpu, camera = lisa.init_scene()

    def word(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    run(cpu, 0x446ca0, 51200, 51200, 1500)
    base = lisa.ASSETS/track/track
    plc = base.with_suffix('.PLC').read_bytes()
    rows = list(struct.iter_unpack('<5i', plc[4:]))
    mesh = base.with_suffix('.MSH').read_bytes()
    assert MODELS+32*len(rows) <= MESH and MESH+len(mesh) <= 0x1600000
    cpu.mem_write(MESH, mesh)
    ids = {}
    for i, (offset, tag, x, y, z) in enumerate(rows):
        obj = MODELS+32*i
        cpu.mem_write(obj+4, words(25600+x, y, 25600+z))
        run(cpu, 0x446d90, obj, MESH+4*offset, 0, 0, 0, -1, (tag >> 12) & 15)
        run(cpu, 0x446eb0, obj)
        ids[word(obj)] = i
    assert len(ids) == len(rows)
    lisa.bind_track(cpu, track)
    sheets = word(0x63c5c8)
    cpu.mem_write(sheets, words(lisa.TEXTURE))
    run(cpu, 0x447280, sheets, 500, 0, 0, 64, 64, 100, lisa.SHADE, 0x915000)
    cpu.mem_write(0x63b5f0, words(lisa.SHADE))
    cpu.mem_write(0x63c5b4, words(lisa.TRANSPARENT))
    commands = word(0x63c5bc)
    cpu.mem_write(CONTEXT, words(commands, lisa.FRAME, lisa.FRAME, lisa.TABLE, 0, 0, 319, 199))
    cpu.mem_write(camera+128, words(253, 207, 24))
    poses = []
    for i in range(36):
        _, _, x, y, z = rows[i*len(rows)//36]
        pitch, yaw, roll = (i%7)*100, i*100, (i%5-2)*15
        side = (0, 12, 0, 16)[i%4]
        for perspective in (0, 1):
            poses.append((25600+x, y+64+(i%6)*80, 25600+z-512, pitch, yaw, roll, 1, side, perspective, -1, 0, 0, 0))
    for i, (size, timer) in enumerate(layouts):
        for view in range(2):
            _, _, x, y, z = rows[(2*i+view)*len(rows)//24]
            poses.append((25600+x, y+144, 25600+z-512, 180, i*300, 0, 1, 0, i%2,
                          size, view, view+1, timer))
    data = track+'\n'+''.join(' '.join(map(str, pose))+'\n' for pose in poses)
    stream = io.BytesIO(subprocess.check_output([binary, '--track-frames'], input=data.encode()))
    triangles = objects = 0
    for pose in poses:
        cpu.mem_write(camera, struct.pack('<7d', *pose[:7]))
        cpu.mem_write(camera+56, words(0, 1, 1, 1, 1, 1, 1, 1, pose[8]))
        size, view, _, timer = pose[9:]
        if size < 0:
            center = 160
            cpu.mem_write(lisa.FRAME, bytes(64000))
        else:
            region, center, clip = layouts[size, timer][view]
            cpu.mem_write(0x63c5d8, words(region))
            cpu.mem_write(CONTEXT+16, clip)
            cpu.mem_write(camera+128, words(200, 164, 25))
            if not view:
                cpu.mem_write(lisa.FRAME, bytes([85])*64000)
        cpu.mem_write(camera+156, words(center, 100, pose[7]))
        run(cpu, 0x4466d0)
        candidates, count, *visible = map(int, stream.readline().split())
        expected = [ids[word(word(0x63c5cc)+4*i)] for i in range(word(camera+96))]
        assert candidates == word(camera+100), (track, pose, candidates, word(camera+100))
        assert visible == expected, (track, pose, visible, expected)
        pointers = struct.unpack(f'<{count+1}I', cpu.mem_read(commands, (count+1)*4))
        assert not pointers[-1] and all(pointers[:-1]), (track, pose, count, word(camera+104))
        for ptr in pointers[:-1]:
            lisa.compare_packet(cpu, ptr, stream)
        run(cpu, 0x40c720, CONTEXT)
        assert cpu.reg_read(lisa.UC_X86_REG_EAX) == 0
        actual, reference = stream.read(64000), cpu.mem_read(lisa.FRAME, 64000)
        if actual != reference:
            diff = [(i%320, i//320, x, y) for i, (x,y) in enumerate(zip(actual, reference, strict=True)) if x != y]
            raise AssertionError((track, pose, count, len(diff), diff[:10]))
        triangles += count
        objects += len(visible)
    assert not stream.read() and triangles
    return len(poses), objects, triangles


if __name__ == '__main__':
    binary = sys.argv[1] if len(sys.argv) > 1 else lisa.ROOT/'port/build-san/rd_phase5b_tests'
    for precision in (0x027f, 0x037f):
        matrices(binary, precision)
    layouts = split_views()
    totals = tuple(map(sum, zip(*(compare(binary, name, layouts) for name in lisa.TRACKS))))
    assert totals == (672, 25825, 113466), totals
    print('Matched %d track passes, %d visible objects and %d triangles.' % totals)
