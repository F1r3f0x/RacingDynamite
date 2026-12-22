"""Render moving retail cars over the original race placements on both platforms."""
import io
import itertools
import struct
import subprocess
import sys

import replay_lisa as lisa
from replay_lisa import ROOT, run, words
from replay_road import reference
from replay_scene import scene
from replay_vehicle_pose import bind_vehicle, update_vehicle
from replay_video_modes import SceneOracle, rectangles
from race_palette.contract import ResolutionOracle, SOURCE, WIDTH, HEIGHT
from race_viewport.scene import SCALE_X, SCALE_Y, PROJ_W, PROJ_H

GRID, MESH, CARS, SPRITES = 0x1900000, 0x1910000, 0x1a00000, 0x1b00000
CONTEXT = 0x498730
TRACKS = ('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')


def track(pe, index):
    name = TRACKS[index]
    base = lisa.ASSETS/name/name
    plc = base.with_suffix('.PLC').read_bytes()
    count, = struct.unpack_from('<I', plc)
    data, links = reference(pe, plc, base.with_suffix('.MSH').read_bytes())
    catalog = []
    objects = scene(pe, index, 0, count, data, links, base.with_suffix('.POS').read_bytes(), catalog)
    next(objects)
    placements = [(MESH+ptr-0x990000, next(objects)) for ptr in catalog]
    # Race_InitGraphicsScene places the lens flares before the first car.
    for binding in objects:
        if binding[0] != 3:
            break
        placements.append((0x498448, binding))
    return data[8+32*count:], placements


def displays():
    resolution, scene_setup = ResolutionOracle(ROOT), SceneOracle(ROOT)
    modes = {-1: (320, 200, (253, 207, 24), None, (65535, 65535), {(0, 0): [(0, 0, 320, 200)]})}
    for mode in range(3):
        result = resolution.observe(None, mode, 'full', control=0x27f)
        writes = {e[1]: e[3] for e in result['accesses'] if e[0] == 'w'}
        width, height = writes[WIDTH], writes[HEIGHT]
        bias, = struct.unpack('<d', words(writes[SOURCE+96], writes[SOURCE+100]))
        camera = writes[SOURCE+88], writes[SOURCE+92], int(bias)
        result = scene_setup.observe(None, 'retail', width=width, height=height, control=0x27f)
        writes = {e[1]: e[3] for e in result['accesses'] if e[0] == 'w'}
        views = {(size, split): rectangles(scene_setup, width, height, split, size)
                 for size in range(4) for split in range(2)}
        modes[mode] = width, height, camera, words(writes[SCALE_X], writes[SCALE_Y]), (writes[PROJ_W], writes[PROJ_H]), views
    return modes


NAMES = ('ONE', 'FOX', 'AI2', 'AI3', 'MAX', 'AI5')
NAME_SHEET = SPRITES+2*65536


def name_texture():
    from replay_pause_pixels import sprite_machine, styles, FONTS, SURFACE, STACK, STOP
    cpu, write, _ = sprite_machine(styles(), mini=True)

    def call(pc, *args):
        write(STACK, STOP, *args)
        cpu.reg_write(lisa.UC_X86_REG_ESP, STACK)
        cpu.emu_start(pc, STOP, count=500000)
        assert cpu.reg_read(lisa.UC_X86_REG_EIP) == STOP

    call(0x456cc0, SURFACE, 256, 256, 10, 8)
    write(0x63f2d8, 0x980000)
    write(FONTS+6*1600+4, 1)
    for i, name in enumerate(NAMES):
        cpu.mem_write(0x970000, name.encode()+b'\0')
        call(0x456660, 0x970000, 6, 12+24*i, 0)
    sheet = bytes(cpu.mem_read(SURFACE, 65536))
    assert any(sheet)
    return sheet


def pack(row, cars):
    poses = [row[:10]]
    for i in range(1, cars):
        x, y, z, ground, pitch, yaw, roll, lean, tilt, wheel = poses[0]
        poses.append((x + (1 if i % 2 else -1) * (38 + i), y, z + (i-3)*42, ground,
                      pitch, yaw + i/8, roll, lean-i, tilt+i, wheel+i))
    return poses


def compare(binary, index, model, meshes, placements, modes, cars=1):
    cpu, camera = lisa.init_scene()
    cpu.mem_map(GRID, 0x300000)

    def word(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    run(cpu, 0x446ca0, 51200, 51200, 1500)
    assert MESH+len(meshes) <= CARS and GRID+32*len(placements) <= MESH
    cpu.mem_write(MESH, bytes(meshes))
    ids = {}
    for i, (mesh, binding) in enumerate(placements):
        desc = GRID+32*i
        sheet, tag, section, attr, linked, *pose = binding
        cpu.mem_write(desc+4, words(*pose))
        run(cpu, 0x446d90, desc, mesh, sheet, tag, section, -1, attr)
        if linked:
            run(cpu, 0x446eb0, desc)
        ids[word(desc)] = i
    parts, _ = bind_vehicle(cpu, model, cars, (1, 4) if cars > 1 else ())
    for desc in parts:
        ids[word(desc)] = len(ids)
    assert len(ids) == len(placements)+len(parts)
    lisa.bind_track(cpu, TRACKS[index])
    sheets = word(0x63c5c8)
    cpu.mem_write(CARS, (lisa.ASSETS.parent/'CARS/CARS.TEX').read_bytes())
    cpu.mem_write(SPRITES, (lisa.ASSETS.parent/'GENERAL/DIVSPR.TEX').read_bytes())
    cpu.mem_write(SPRITES+65536, (lisa.ASSETS.parent/'GENERAL/LIGHT.TEX').read_bytes())
    for i, bank in enumerate((lisa.TEXTURE, CARS, SPRITES, SPRITES+65536)):
        cpu.mem_write(sheets+4*i, words(bank))
        run(cpu, 0x447280, sheets+4*i, 500, 0, 0, 64, 64, 100, lisa.SHADE, 0x915000)
    if cars > 1:
        labels = name_texture()
        cpu.mem_write(NAME_SHEET, labels)
        cpu.mem_write(sheets+32, words(NAME_SHEET))
        run(cpu, 0x447280, sheets+32, 500, 0, 0, 64, 64, 100, lisa.SHADE, 0x915000)
    cpu.mem_write(0x63b5f0, words(lisa.SHADE))
    cpu.mem_write(0xa40000, (lisa.ASSETS/TRACKS[index]/(TRACKS[index]+'.PAN')).read_bytes())
    cpu.mem_write(0x63c5f4, words(0xa40000))
    cpu.mem_write(0x63c5b4, words(lisa.TRANSPARENT))
    commands = word(0x63c5bc)
    rows = []
    for mode in modes:
        for i in range(12):
            x, y, z = placements[i*5][1][5:8]
            row = (x+i*2.5, y-12, z+i*3, y, (i-6)/128, i/2, (i%5-2)/64, i-5, 8-i, i*5-30)
            size, side = (0, 0) if mode < 0 else divmod((i+model+index) % 12, 3)
            for perspective in range(2):
                rows.append((*row, x, y+85, z-210, 200, 0, 0, perspective,
                             mode, size, int(side != 0), int(side == 2)))
    inputs = [(*itertools.chain.from_iterable(pack(row, cars)), *row[10:]) for row in rows]
    names = ' '.join(NAMES)+'\n' if cars > 1 else ''
    data = f'{model}\n'+names+''.join(' '.join(map(str, row))+'\n' for row in inputs)
    output = subprocess.check_output([binary, str(index), '--vehicle-frames' if cars == 1 else '--grid-frames'], input=data.encode())
    stream = io.BytesIO(output)
    if cars > 1:
        actual = stream.read(65536)
        assert actual == labels, [(i, a, b) for i, (a, b) in enumerate(zip(actual, labels)) if a != b][:10]
    checked_labels = set()
    last_mode = None
    # Use the original surface. The small standalone Lisa test buffer
    # ends at the lookup tables after 64 KiB.
    frame = 0x563db0
    for row in rows:
        mode, size, split, view = row[-4:]
        width, height, projection, flare, tip, views = modes[mode]
        if mode != last_mode:
            cpu.reg_write(lisa.UC_X86_REG_EAX, width)
            cpu.reg_write(lisa.UC_X86_REG_EBX, height)
            cpu.reg_write(lisa.UC_X86_REG_ESI, 0)
            run(cpu, 0x44f070)
            cpu.mem_write(camera+128, words(*projection))
            if flare:
                cpu.mem_write(SCALE_X, flare)
            if model == 7:
                cpu.mem_write(PROJ_W, words(tip[0]))
                cpu.mem_write(PROJ_H, words(tip[1]))
                run(cpu, 0x423f70, 0)
                assert cpu.mem_read(0x527f80+132, 8) == words(tip[0]*50, tip[1]*50)
            last_mode = mode
        left, top, right, bottom = views[size, split][view]
        cpu.mem_write(CONTEXT, words(commands, frame, frame, lisa.TABLE, left, top, right-1, bottom-1))
        center = width//2 if not split else width//4 * (1 if view else 3)
        # Match the initial visibility scan selected by Race_InitSceneAndCars.
        cpu.mem_write(camera+156, words(center, height//2, 25 if index == 2 else 0))
        for slot, pose in enumerate(pack(row, cars)):
            update_vehicle(cpu, pose, slot)
        cpu.mem_write(camera, struct.pack('<7d', *row[10:16], 1))
        cpu.mem_write(camera+56, words(0, 1, 1, 1, 1, 1, 1, 1, row[16]))
        cpu.mem_write(frame, bytes(width*height))
        run(cpu, 0x4466d0)
        candidates, count, *visible = map(int, stream.readline().split())
        expected = [ids[word(word(0x63c5cc)+4*i)] for i in range(word(camera+96))]
        assert candidates == word(camera+100), (row, candidates, word(camera+100))
        assert visible == expected, (row, visible, expected)
        assert set(range(len(placements), len(ids))).issubset(visible), (row, visible)
        pointers = struct.unpack(f'<{count+1}I', cpu.mem_read(commands, (count+1)*4))
        assert not pointers[-1] and all(pointers[:-1]), (row, count, word(camera+104))
        # Require a real car texture packet, even on frames with many
        # background triangles and in both perspective settings.
        assert any(CARS <= word(p + (32 if word(p) in (17, 18, 22) else 4)) < SPRITES
                   for p in pointers[:-1] if word(p) in (17, 18, 20, 21, 22)), (model, row)
        run(cpu, 0x40c720, CONTEXT)
        assert cpu.reg_read(lisa.UC_X86_REG_EAX) == 0
        actual, ref = stream.read(width*height), cpu.mem_read(frame, width*height)
        if actual != ref:
            diff = [(j%width, j//width, a, b) for j, (a,b) in enumerate(zip(actual,ref,strict=True)) if a != b]
            raise AssertionError((index, model, row, len(diff), diff[:10]))
        if cars > 1 and mode not in checked_labels:
            # Confirm that matching frames include visible name pixels.
            cpu.mem_write(NAME_SHEET, bytes(65536))
            cpu.mem_write(frame, bytes(width*height))
            run(cpu, 0x40c720, CONTEXT)
            assert cpu.reg_read(lisa.UC_X86_REG_EAX) == 0
            if cpu.mem_read(frame, width*height) != ref:
                checked_labels.add(mode)
            cpu.mem_write(NAME_SHEET, labels)
    if cars > 1:
        assert checked_labels == set(modes), (index, checked_labels)
    assert not stream.read()
    return len(rows)


def main(binary):
    pe = lisa.pefile.PE(data=lisa.load_target(ROOT)[1])
    modes = displays()
    for index, name in enumerate(TRACKS):
        assets = track(pe, index)
        total = sum(compare(binary, index, model, *assets, modes) for model in range(11))
        grid = compare(binary, index, 7, *assets, modes, cars=6)
        print(f'{name} matched {total} moving vehicle frames and {grid} six-car frames.')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else ROOT/'port/build-san/rd_scene_tests')
