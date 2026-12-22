"""Compare the car-selection previews with Windows Menu_DrawCarModel."""
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from replay_driving import BINARY, ROOT, RIGHT, LEFT, DOWN, UP, ENTER, run

sys.path[:0] = [str(ROOT / 'tests'), str(ROOT / 'tools')]
from menu_car.oracle import CAMERA, MODELS, Oracle, bits
from menu_draw_page_frame.run import FrameOracle, ENTRY, END, RDATA_BASE, load_target, pefile
from unicorn import UC_HOOK_CODE
from sprite_raster.oracle import (AREA, PREPARED, POSITION, ENTRY as RASTER, FRAME, LOOKUP,
                                  TEXTURE, STACK, STOP, BASE, words, Uc, UC_ARCH_X86,
                                  UC_MODE_32, UC_X86_REG_ESI, UC_X86_REG_ESP, UC_X86_REG_EIP)


class RetailFrame(FrameOracle):
    def __init__(self):
        # Only the candidate needs constants extracted from a production object.
        self.image = pefile.PE(data=load_target(ROOT)[1]).get_memory_mapped_image()
        self.rdata_mem = bytes(END - RDATA_BASE)
        self.vm = self.engine(None)
        self.vm.uc.hook_add(UC_HOOK_CODE, self.set_cars, begin=ENTRY, end=ENTRY)

    def set_cars(self, cpu, *_):
        cpu.mem_write(0x4bf5c0, struct.pack("<2i", self.selected, self.selected))
        cpu.mem_write(0x4be6e0, struct.pack('<7i', 0, 2, 3, 4, 5, 7, 8))

    def preview(self, page, timer, direction=0, selected=0):
        self.selected = selected
        result = self.observe(self.vm, True, page=page, dt=.576, car_cnt=7,
                              sel_car=selected, move_t=timer, move_dir=direction, track_t=timer)
        return result['accesses']


def compare():
    frame = RetailFrame()
    oracle = Oracle(ROOT)
    menu = ROOT / 'build/port-assets/data/BALTAZAR/DATA'
    ids = [r[1] for r in struct.iter_unpack('<5i', (menu / 'MENUCAR.PLC').read_bytes()[4:])]
    angles = [0]*11
    available = [0, 2, 3, 4, 5, 7, 8]
    presses = {136: RIGHT, 156: LEFT, 176: LEFT, 186: RIGHT, 194: RIGHT}
    events = [(key, tick, tick+1) for tick, key in presses.items()]
    rows = run([ENTER]*3, events, 212)
    count = 0
    timer = direction = banner = 0
    for tick, row in enumerate(rows[4:], 4):
        selected = row['menu']['value']
        if tick in presses and tick != 186:  # Released during the input delay.
            timer = 1
            direction = 1 if presses[tick] == RIGHT else -1
        elif timer:
            timer += 27
            if timer >= 400:
                timer = direction = 0
        if 160 <= timer < 187:
            banner = available[selected]
        calls = frame.preview(4, timer, direction, selected)
        expected_cars = [e[1:] for e in calls if e[0] == 'car']
        assert row['preview'][:2] == [timer, banner], (tick, row['preview'])
        if timer:
            scale, = [e[4] for e in calls if e[0] == 'spr_xf']
            assert abs(row['preview'][2] - scale) < .000006
        for slot, (actual, expected) in enumerate(zip(row['menu_cars'], expected_cars, strict=True)):
            car, angle, delta, distance, x, y = actual
            assert (car, delta, x, y) == (*expected[:2], *expected[3:]), (tick, actual, expected)
            assert math.isclose(distance, expected[2], abs_tol=.000001)
            params = dict(ids=ids, car=car, angle=angles[car], delta=delta,
                          distance=bits(distance), cx=x, cy=y)
            ref = oracle.capture(None, params)
            assert ref['final']['outcome'] == 'returned'
            cpu = oracle._get_vm(None).uc
            addr = MODELS + ids.index(car)*32 + 20
            expected, = struct.unpack('<i', cpu.mem_read(addr, 4))
            assert angle == expected, (row['tick'], car, angle, expected)
            if slot == len(expected_cars)-1:
                assert row['preview_camera'] == list(struct.unpack('<2d', cpu.mem_read(CAMERA+8, 16)))
            angles[car] = angle
            count += 1
    assert count == 624 + 60
    print(f'Matched {count} Windows car rotations and 208 final camera positions.')


def tracks():
    frame = RetailFrame()
    rows = run([ENTER, ENTER, DOWN, ENTER, ENTER], [(DOWN, 12, 13), (UP, 32, 33)], 50)
    for start, old, new in [(12, 1, 2), (32, 2, 1)]:
        for step in range(16):
            timer = 1 + step*27 if step < 15 else 0
            actual = rows[start+step]['preview']
            assert actual[:2] == [timer, 11 + (old if 0 < timer < 200 else new)], actual
            calls = frame.preview(6, timer)
            if timer:
                scale, = [e[4] for e in calls if e[0] == 'spr_xf']
                assert abs(actual[2] - scale) < .000006
            else:
                assert actual[2] == 1
    print('Checked two track preview transitions including both image swaps.')


def rasterizer():
    raw = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(BASE, raw.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(BASE, raw.get_memory_mapped_image())
    cpu.mem_map(AREA, 0x50000)
    cpu.mem_map(STACK & ~4095, 4096)

    def call(entry, *args):
        cpu.mem_write(STACK, words(STOP, *args))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(entry, STOP, count=2000000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP

    # Three edge buffers per workspace, normally allocated at startup.
    cpu.mem_write(0x51aa5c, words(0x761000, 0x764000, 0x767000))
    cpu.mem_write(0x51a9d8, words(0x76a000, 0x76d000, 0x770000))
    call(0x456f60, FRAME, 320, 320, 200, 8)
    assets = ROOT / 'build/port-assets/data/BALTAZAR/DATA'
    cpu.mem_write(LOOKUP, (assets / 'MENU.TAB').read_bytes())

    def draw(scene, timer, slot, track=False):
        name, w, h, x, y, ox, oy = (('TRK_SPR', 115, 99, 251, 136, 0x3980, 0x3980) if track else
                                   ('BILAR', 186, 61, 160, 90, 0x5d00, 0x1e80))
        image = (assets / (name+'.PIC')).read_bytes()
        texture = bytearray(65536)
        for row in range(h):
            src = 846 + (slot*h+row)*w
            texture[row*256:row*256+w] = image[src:src+w]
        cpu.mem_write(TEXTURE, bytes(texture))
        cpu.mem_write(FRAME, scene)
        coeff = AREA+0x300
        scale = struct.unpack('<f', struct.pack('<f', min(1, abs(1-timer/(200 if track else 160)))))[0]
        fixed = int(scale*65536)
        cpu.mem_write(coeff, words(fixed, 0, 0, fixed))
        cpu.mem_write(AREA, words(4, POSITION, PREPARED, coeff if timer else 0))
        cpu.mem_write(PREPARED, words(ox, oy, 0, 0, w*256, h*256, TEXTURE, LOOKUP))
        cpu.mem_write(POSITION, words(x*256, y*256))
        cpu.reg_write(UC_X86_REG_ESI, AREA)
        call(RASTER)
        return bytes(cpu.mem_read(FRAME, 64000))
    return draw


def transitions(folder):
    draw = rasterizer()
    stream = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--backdrop'],
                                     input=b'16 ' * 32)
    for track in (False, True):
        route = [ENTER, ENTER, DOWN, ENTER, ENTER, DOWN] if track else [ENTER]*3+[RIGHT]
        for step in range(16):
            ticks = len(route)*2 - 1 + step
            path = folder / f'preview-{track}-{step}.tga'
            subprocess.run([BINARY, '--ticks', str(ticks), '--frame-out', path] +
                           [item for key in route for item in ('--tap', str(key))], check=True)
            pixels = path.read_bytes()[786:]
            scene = bytearray(stream[(ticks-2)*64000:(ticks-1)*64000])
            timer = 1+step*27 if step < 15 else 0
            if track:
                # To the right of all seven labels the panel shade uses texel zero.
                shade = (ROOT / 'build/port-assets/data/BALTAZAR/DATA/MENU.TAB').read_bytes()
                for y in range(59, 197):
                    for x in range(280, 319):
                        scene[y*320+x] = shade[scene[y*320+x]]
                slot = 1 if 0 < timer < 200 else 2
                region = (280, 309, 78, 177)
            else:
                slot = 0 if 0 < timer < 160 else 2
                region = (67, 253, 59, 121)
            expected = draw(bytes(scene), timer, slot, track)
            left, right, top, bottom = region
            diffs = [(x,y,pixels[y*320+x],expected[y*320+x]) for y in range(top,bottom)
                     for x in range(left,right) if pixels[y*320+x] != expected[y*320+x]]
            assert not diffs, (track, step, len(diffs), diffs[:2])

    print('Matched Windows sprite pixels in 16 banner frames and 16 exposed preview strips.')


def frames(folder):
    rendered = []
    backgrounds = []
    ticks_to_check = (6, 27, 49, 70, 111)
    for ticks in ticks_to_check:
        for taps, target in ((3, rendered), (1, backgrounds)):
            path = folder / f'{ticks}-{taps}.tga'
            subprocess.run([BINARY, '--ticks', str(ticks), '--frame-out', path] +
                           ['--tap', '28']*taps, check=True)
            target.append(path.read_bytes()[786:])
    # The upper left corner shows the same moving scene on both pages.
    assert len({p[:60] for p in rendered}) == len(rendered)
    assert all(p[:60] == b[:60] for p, b in zip(rendered, backgrounds))
    # Compare the entire sprite, including transparent and blended texels.
    stream = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--backdrop'],
                                     input=b'16 ' * max(ticks_to_check))
    scenes = [stream[(tick-2)*64000:(tick-1)*64000] for tick in ticks_to_check]
    assets = ROOT / 'build/port-assets/data/BALTAZAR/DATA'
    shade = (assets / 'MENU.TAB').read_bytes()
    for name, x, y, w, h in [('IGN_LOGO', 75, 2, 173, 57), ('BILAR', 67, 59, 186, 61)]:
        pixels = (assets / (name + '.PIC')).read_bytes()[846:846+w*h]
        for i, color in enumerate(pixels):
            offset = (y + i//w)*320 + x + i%w
            for frame, scene in zip(rendered, scenes):
                assert frame[offset] == shade[color*256 + scene[offset]], (name, offset)
    for x in (78, 159, 240):
        # Mask the exposed background so scenery motion cannot pass as car rotation.
        samples = range(148, 168)
        silhouettes = {bytes(p[i] if p[i] != b[i] else 0 for y in samples
                             for i in range(y*320+x-20, y*320+x+20))
                       for p, b in zip(rendered, backgrounds)}
        assert len(silhouettes) == len(rendered)


if __name__ == '__main__':
    compare()
    tracks()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        frames(Path(tmp))
        transitions(Path(tmp))
