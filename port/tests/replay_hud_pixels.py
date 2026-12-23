"""Compare combined instrument pixels against the original Windows HUD and rasterizers."""
from itertools import product
import math
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
from replay_lisa import (ROOT, machine, pefile, load_target, words, run, UC_X86_REG_ESP,
                         UC_X86_REG_FPCW, UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ESI)
from replay_pause_pixels import styles
from replay_video_modes import rectangles, LayoutOracle, SceneOracle

DATA = ROOT/'build/port-assets/data'
RACERS, PLAYERS, CAMS, CONFIGS, ROAD = 0x970000, 0x980000, 0x981000, 0x982000, 0x983000
PAN, FRAME, ATLAS = 0x990000, 0x563db0, 0x1000000


def reference(pe, style, mode, layout, width, height, views):
    cpu = machine(pe)
    cpu.reg_write(UC_X86_REG_FPCW, 0x37f)
    cpu.reg_write(UC_X86_REG_EAX, width)
    cpu.reg_write(UC_X86_REG_EBX, height)
    cpu.reg_write(UC_X86_REG_ESI, 0)
    run(cpu, 0x44f070)
    cpu.mem_map(ATLAS, 0x500000)

    def write(addr, *vals):
        cpu.mem_write(addr, words(*vals))

    serial = 0

    def sprite(sheet, offset, pitch, w, h):
        nonlocal serial
        page = ATLAS+serial*65536
        serial += 1
        assert serial < 80
        for row in range(h):
            start = offset+pitch*row
            cpu.mem_write(page+256*row, sheet[start:start+w])
        desc, handle = 0x950000+serial*64, 0x960000+serial*12
        write(0x940000+4*serial, desc)
        write(desc, 0, w, h, 0, page, 256)
        write(handle, serial, 0, 0)
        return handle

    # Supply the original image descriptors and fixed-pitch atlas pages.
    write(0x520388, 80, 0x940000)
    write(0x50ebb4, 0x457020)
    write(0x50ebbc, 0x4571b0)
    coords, text, assets = 0x497c28+layout*112, 0x497bc8+layout*32, 0x4974f8+layout*576
    sheet = (DATA/('S_PANGFX.PIC', 'N_PANGFX.PIC', 'H_PAN1.PIC')[layout]).read_bytes()
    gears = (DATA/'H_PAN2.PIC').read_bytes() if layout == 2 else sheet
    start = (DATA/'N_PANGFX.PIC').read_bytes()
    pitch = (123, 227, 256)[layout]
    for i, rect in enumerate((0, 1, 2, 3, 26, *range(4, 13), 27, 28, 29)):
        x, y, w, h = struct.unpack('<4i', cpu.mem_read(assets+16*rect, 16))
        handle = sprite(gears if 5 <= i <= 13 else sheet, 846+y*pitch+x, pitch, w, h)
        write(0x5285e0+4*i, handle)
    for i in range(4):
        write(0x5285e0+4*(29+i), sprite(start, 846+227*(139+33*i)+123, 227, 104, 33))
    signs = (DATA/('S_SIGNS.PIC', 'N_SIGNS.PIC', 'H_SIGNS.PIC')[layout]).read_bytes()
    stride = (56, 112, 256)[layout]
    x, y, w, h = struct.unpack('<4i', cpu.mem_read(assets+136*4, 16))
    for i in range(16):
        offset = 846+stride*(y+h*(i//4))+x+w*(i%4)
        write(0x5285e0+4*(33+i), sprite(signs, offset, stride, w, h))
    def install_font(slot, name, style_id, letters=None):
        font = (DATA/f'FONTS/{name}.LFT').read_bytes()
        addr = 0x63f2e0 + 1600*slot
        write(addr, 1, 0, 0, *style[style_id])
        cpu.mem_write(addr+24, font[6:12])
        cpu.mem_write(addr+1152, font[1676:2124])
        h, = struct.unpack_from('<H', font, 10)
        for j, offset in enumerate(struct.unpack_from('<224i', font, 12)):
            w, = struct.unpack_from('<h', font, 1676+2*j)
            if offset != -1 and w > 0 and (letters is None or j+32 in letters):
                cpu.mem_write(addr+30+j, b'\1')
                write(addr+256+j*4, sprite(font, 2124+offset, w, w, h))

    for slot, (name, first) in enumerate((('YELLOW', 17), ('POS', 23), ('SPEED', 26))):
        write(0x5285e0+4*(first+layout), slot)
        install_font(slot, name + ('_S', '', '_H')[layout], 8+layout*3+slot)
    system = 7 if mode else 6
    install_font(3, 'SMALL' if mode else 'MINI', system, b'AB')
    write(0x527f2c, system)
    write(0x552fd0+4*system, 3)
    write(0x553000, width)
    write(0x552f24, 0x9c0000)
    for slot, label in enumerate((b'AB', b'BA', b'A')):
        target = slot-1 if len(views) == 2 else -1
        cpu.mem_write(0x9c0000+120*slot, struct.pack('<i100s4i', 1, label, 80, 8, 0, target))

    def formatter(cpu, *args):
        sp = cpu.reg_read(UC_X86_REG_ESP)
        dst, fmt, a, b, c = struct.unpack('<IIiii', cpu.mem_read(sp+4, 20))
        template = bytes(cpu.mem_read(fmt, 32)).split(b'\0')[0]
        values = (a, b, c)[:template.count(b'%')]
        value = template % values
        cpu.mem_write(dst, value+b'\0')
        cpu.reg_write(UC_X86_REG_EAX, len(value))

    cpu.mem_write(0x4695c0, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, formatter, begin=0x4695c0, end=0x4695c0)
    # Silence countdown sound while retaining notification draws.
    cpu.mem_write(0x43e710, b'\xc3')
    for addr, val in ((0x54f9d4, layout), (0x55306c, len(views)-1), (0x6192f0, 2),
                      (0x553770, text), (0x527f6c, 1), (0x552fc0, mode), (0x63c5bc, 0x930000),
                      (0x63c600, 0x931000), (0x552ffc, PLAYERS), (0x5daffc, RACERS),
                      (0x5dfe64, PAN), (0x552f60, ROAD), (0x552e40, ROAD+1024),
                      (0x5daff4, CONFIGS), (0x563d8c, assets), (0x553780, coords), (0x563d54, CAMS)):
        write(addr, val)
    cpu.mem_write(PAN, (DATA/'LEVELS/CANADA/CANADA.PAN').read_bytes())
    cpu.mem_write(0x563d80, struct.pack('<d', 1.))
    cpu.mem_write(0x5285d8, struct.pack('<d', 300.))
    for i, rect in enumerate(views):
        write(PLAYERS+i*76+44, *rect)
    background = bytes((i*17+i//width)&255 for i in range(width*height))
    run(cpu, 0x456f60, FRAME, width, width, height, 8)
    write(0x63f2d8, PAN)

    before_messages = []

    def capture(cpu, *args):
        before_messages.append(bytes(cpu.mem_read(FRAME, width*height)))

    cpu.hook_add(UC_HOOK_CODE, capture, begin=0x441250, end=0x441250)

    def render(player, laps, gear, flash, rpm, angle, speed, charge, countdown, sign,
               shake, paused, network, seed, level, active, scene):
        racer = RACERS+player*0x484c
        write(racer+0x5f8, 0)
        write(ROAD+1024+8, sign)
        write(racer+0x374, laps)
        write(racer+0x39c, 2)
        write(racer+0x27c, gear)
        write(racer+0x53c, active, flash)
        write(0x494990, paused)
        write(0x552f10, network)
        write(0x4bb08c, seed)
        cpu.mem_write(CONFIGS+200*player+0x38, struct.pack('<d', shake))
        cpu.mem_write(racer+0x280, struct.pack('<3d', level, rpm, angle))
        cpu.mem_write(racer+0x3a4, struct.pack('<6d', 51.25, 11.5, 0., 13.25, 14.5, 12.))
        cpu.mem_write(racer+0x534, struct.pack('<d', charge))
        cpu.mem_write(CAMS+464*player+0x98, struct.pack('<d', speed))
        cpu.mem_write(0x552e48, struct.pack('<d', countdown))
        cpu.mem_write(FRAME, scene if sign else background)
        run(cpu, 0x43ef30, player, 0)
        pixels = bytes(cpu.mem_read(FRAME, width*height))
        assert len(before_messages) == 1 and before_messages.pop() != pixels, (mode, views, player)
        state = cpu.mem_read(0x4bb08c, 4) + cpu.mem_read(racer+0x540, 4) + cpu.mem_read(racer+0x280, 8)
        return state, pixels

    return render


def main(binary):
    pe = pefile.PE(data=load_target(ROOT)[1])
    style = styles()
    scene, oracle = SceneOracle(ROOT), LayoutOracle(ROOT)
    count = 0
    for mode, size, split in product(range(3), range(4), range(2)):
        width, height = ((320, 200), (640, 480), (800, 600))[mode]
        views = rectangles(scene, width, height, split, size)
        layout = oracle.observe(None, 'table', mode, size, split)['final']['state'][1]
        render = reference(pe, style, mode, layout, width, height, views)
        rows = [(player, i%4, i%3, i, 20+i*11, i*32, -10+i*7, (5, 55, 100)[i%3], timer, 0)
                for player in range(1+split) for i, timer in enumerate((-1, -1, -1, -1, 75, 120, 170))]
        rows.extend((player, 2, 1, 1, 90, 115, 47, 33, -1, sign)
                    for player in range(1+split) for sign in (1, 8, 16))
        rows = [(*row, 0, 0, 2, 1, row[2]*4, 0) for row in rows]
        # Check the 270-degree stop and a speed truncation boundary together.
        rows.extend((player, 2, 2, 6, 120, 254, 3/3.6, 100, 120, 8, 25, 0, 2, 1, 7.75, 0)
                    for player in range(1+split))
        # A charge just above an exact bar height must paint the preceding
        # row even when binary64 subtraction would round back to the boundary.
        boundary = (8.4, 4.2, 2.)[layout]
        rows.extend((player, 2, 2, 0, 85, 115, 47, charge, -1, 0, 0, 0, 2, 1, 8, 0)
                    for player in range(1+split)
                    for charge in (math.nextafter(boundary, 0.), boundary, math.nextafter(boundary, math.inf)))
        # Shake shifts the dial independently. Include both signs, locked
        # pause, network play, and gear changes through the clamp points.
        for player in range(1+split):
            for i, shake in enumerate((.01, 24.99, 25., 127.5, 500., 500., 127.5, 25., -0.)):
                rows.append((player, 2, i%3, i%2, 85, 115, 47, (0, 19.99, 20, 99.99, 100)[i%5],
                             -1, 8, shake, (0, 0, 0, 0, 0, 1, 1, 2, 0)[i], 2 if i != 6 else 3,
                             (1, 30000, 841, 123456)[i%4], (7.5, 3.75, 1.5)[i%3], i%2))
        data = f'{mode} {size} {split}\n'+''.join(' '.join(map(str, row))+'\n' for row in rows)
        raw = subprocess.check_output([binary, '--hud-pixels'], input=data.encode())
        step = width*height
        track, raw = raw[:step], raw[step:]
        stride = step+16
        assert len(raw) == len(rows)*stride and any(track)
        for i, row in enumerate(rows):
            state, expected = render(*row, track)
            start = i*stride
            assert raw[start:start+16] == state, (mode, size, split, row, state.hex(), raw[start:start+16].hex())
            actual = raw[start+16:start+stride]
            if actual != expected:
                diff = [(j%width, j//width, a, b) for j,(a,b) in enumerate(zip(actual,expected)) if a != b]
                raise AssertionError((mode, size, split, row, len(diff), diff[:6], diff[-4:]))
            count += 1
    print(f'Matched {count} instrument and notification overlays in all 24 Windows viewport layouts.')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else ROOT/'port/build-san/rd_camera_tests')
