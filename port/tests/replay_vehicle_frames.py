"""Render moving retail cars over the original race placements on both platforms."""
import io
import struct
import subprocess
import sys

import replay_lisa as lisa
from replay_lisa import ROOT, run, words
from replay_road import reference
from replay_scene import scene
from replay_vehicle_pose import bind_vehicle, update_vehicle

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


def compare(binary, index, model, meshes, placements):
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
    parts, _ = bind_vehicle(cpu, model)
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
    cpu.mem_write(0x63b5f0, words(lisa.SHADE))
    cpu.mem_write(0x63c5b4, words(lisa.TRANSPARENT))
    commands = word(0x63c5bc)
    cpu.mem_write(CONTEXT, words(commands, lisa.FRAME, lisa.FRAME, lisa.TABLE, 0, 0, 319, 199))
    cpu.mem_write(camera+128, words(253, 207, 24))
    cpu.mem_write(camera+156, words(160, 100, 0))
    rows = []
    for i in range(12):
        x, y, z = placements[i*5][1][5:8]
        row = (x+i*2.5, y-12, z+i*3, y, (i-6)/128, i/2, (i%5-2)/64, i-5, 8-i, i*5-30)
        for perspective in range(2):
            rows.append((*row, x, y+85, z-210, 200, 0, 0, perspective))
    data = f'{model}\n'+''.join(' '.join(map(str, row))+'\n' for row in rows)
    output = subprocess.check_output([binary, str(index), '--vehicle-frames'], input=data.encode())
    stream = io.BytesIO(output)
    for row in rows:
        update_vehicle(cpu, row[:10])
        cpu.mem_write(camera, struct.pack('<7d', *row[10:16], 1))
        cpu.mem_write(camera+56, words(0, 1, 1, 1, 1, 1, 1, 1, row[-1]))
        cpu.mem_write(lisa.FRAME, bytes(64000))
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
        actual, ref = stream.read(64000), cpu.mem_read(lisa.FRAME, 64000)
        if actual != ref:
            diff = [(j%320, j//320, a, b) for j, (a,b) in enumerate(zip(actual,ref,strict=True)) if a != b]
            raise AssertionError((index, model, row, len(diff), diff[:10]))
    assert not stream.read()
    return len(rows)


def main(binary):
    pe = lisa.pefile.PE(data=lisa.load_target(ROOT)[1])
    for index, name in enumerate(TRACKS):
        assets = track(pe, index)
        total = sum(compare(binary, index, model, *assets) for model in range(11))
        print(f'{name} matched {total} moving vehicle frames.')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else ROOT/'port/build-san/rd_scene_tests')
