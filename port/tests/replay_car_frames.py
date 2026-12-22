"""Replay the Windows car pages and rasterizer using centered Linux mesh packets."""
import io
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
import replay_lisa as lisa
from replay_menu_frames import ART, FRAME, ROOT, reference, UC_X86_REG_ESP, words


PLACEMENTS, MODELS, CAMERA, VISIBLE = 0x1500000, 0x1501000, 0x1502000, 0x1503000
CONTEXT = 0x498730


class Cars:
    def __init__(self, stream):
        self.stream = stream
        self.raster = lisa.machine(lisa.pefile.PE(data=lisa.load_target(ROOT)[1]))
        texture = (ART/'MENUCAR.TEX').read_bytes()
        self.size = len(texture)
        self.raster.mem_write(lisa.TEXTURE, texture)
        for addr in (lisa.TABLE, lisa.SHADE):
            self.raster.mem_write(addr, (ART/'MENU.TAB').read_bytes())
        self.raster.mem_write(lisa.TRANSPARENT, bytes(range(256)) + b''.join(bytes([i])*256 for i in range(1, 256)))
        self.draws = self.poses = 0

    def install(self, cpu, sprite, write):
        self.write = write
        data = (ART/'BILAR.PIC').read_bytes()
        self.banners = [sprite(data, 846+i*11346, 186, 61, 186, 0x5d00, 0x1e80) for i in range(11)]
        write(0x4be800, sprite((ART/'CAR_SEL.PIC').read_bytes(), 846, 255, 74, 255))
        # Retain Menu_DrawCarModel. Supply the placement table and intercept
        # only the Lisa grid, mesh projection and raster service calls.
        cpu.mem_map(PLACEMENTS, 0x4000)
        plc = (ART/'MENUCAR.PLC').read_bytes()
        self.ids = [row[1] for row in struct.iter_unpack('<5i', plc[4:])]
        cpu.mem_write(PLACEMENTS, plc)
        for addr, pointer in ((0x4be604, PLACEMENTS), (0x4be570, MODELS),
                              (0x4be818, CAMERA), (0x63c5cc, VISIBLE)):
            write(addr, pointer)
        for i, model in enumerate(self.ids):
            write(MODELS+32*i, model+1)
        for addr in (0x446f30, 0x4466d0, 0x40c720):
            cpu.mem_write(addr, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, self.draw, begin=0x40c720, end=0x40c720)

    def prepare(self, addr, selected, variant):
        write = self.write
        direction = -1 if variant >= 600 else 1
        timer = variant % 500 - 100 + 27 if variant else 0
        slot = (selected-direction) % 11 if 0 < timer < 160 else selected
        write(0x4be848, self.banners[slot])
        write(0x4be87c, timer)
        write(0x4be5fc, direction)
        write(0x4be858, 11)
        write(0x4be6e0, *range(11))
        write(0x4bf5c0, selected, selected)
        write(addr[23]+20, 1)
        write(addr[20]+20, 0)
        write(0x4beb40, *struct.unpack('<II', struct.pack('<d', .576)))

    def draw(self, cpu, address, size, user):
        sp = cpu.reg_read(UC_X86_REG_ESP)
        assert cpu.mem_read(sp+4, 4) == words(CONTEXT)
        model, cx, cy, angle, y, z, count = map(int, self.stream.readline().split())
        assert cpu.mem_read(VISIBLE, 4) == words(model+1)
        assert cpu.mem_read(CAMERA+8, 16) == struct.pack('<dd', y, z)
        pos = MODELS+32*self.ids.index(model)+20
        assert cpu.mem_read(pos, 4) == words(angle), (model, angle, cpu.mem_read(pos, 4))
        base, secondary = struct.unpack('<II', cpu.mem_read(CONTEXT+4, 8))
        offset = base-FRAME
        assert base == secondary and offset == (cy-100)*320 + cx-160
        self.poses += 1
        if not count:
            return
        self.raster.mem_write(lisa.FRAME, bytes(cpu.mem_read(FRAME, 64000)))
        self.raster.mem_write(lisa.CTX+4, words(lisa.FRAME+offset, lisa.FRAME+offset))
        frame = lisa.submit(self.raster, self.stream, count, self.size)
        cpu.mem_write(FRAME, frame)
        self.draws += 1


def cases():
    for lang in range(6):
        for page in (16, 17):
            for car in range(11):
                yield lang, page, car, 0, 0
            for base in (101, 601):
                for step in range(14):
                    yield lang, page, (lang+page) % 11, base+27*step, 0


def main(binary):
    rows = list(cases())
    data = ''.join('%d %d %d %d %d\n' % row for row in rows)
    stream = io.BytesIO(subprocess.check_output([binary, '--menu-frames'], input=data.encode()))
    cars = Cars(stream)
    render = reference(cars)
    for i, (lang, page, selected, variant, idle) in enumerate(rows):
        profile, timer = stream.read(1431), stream.read(8)
        actual, background = stream.read(64000), stream.read(64000)
        expected = render(lang, page, 0, variant, timer, (i+1)*16, profile, background)
        if actual != expected:
            diffs = [(n%320, n//320, a, b) for n,(a,b) in enumerate(zip(actual, expected)) if a != b]
            raise AssertionError((rows[i], len(diffs), diffs[:5]))
    assert not stream.read()
    assert cars.poses == 1740 and cars.draws == 1716
    print(f'Matched {len(rows)} car-selection frames, {cars.poses} poses and {cars.draws} Windows raster passes.')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else ROOT/'port/build-san/rd_camera_tests')
