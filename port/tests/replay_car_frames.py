"""Replay the Windows car pages and rasterizer from the original retail meshes."""
import io
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
import replay_lisa as lisa
from replay_menu_frames import ART, FRAME, ROOT, reference, UC_X86_REG_ESP, words


PLACEMENTS, MODELS, MESH = 0x1500000, 0x1501000, 0x1510000
CONTEXT = 0x498730


class Cars:
    def __init__(self, stream, precision=0x027f):
        self.stream = stream
        self.raster = lisa.machine(lisa.pefile.PE(data=lisa.load_target(ROOT)[1]))
        cpu = self.raster
        # Keep the scene in a separate Windows image so the menu font
        # allocator and its scratch regions cannot overlap the Lisa heap.
        cpu.reg_write(lisa.UC_X86_REG_FPCW, precision)
        cpu.mem_map(PLACEMENTS, 0x400000)
        heap = 0x1600000

        def allocate(cpu, pc, size, data):
            nonlocal heap
            count, stride = struct.unpack('<II', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+4, 8))
            cpu.reg_write(lisa.UC_X86_REG_EAX, heap)
            heap += (count*stride+15) & ~15
            assert heap < 0x1900000

        cpu.mem_write(0x4692c0, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, allocate, begin=0x4692c0, end=0x4692c0)
        lisa.run(cpu, 0x4468d0)
        self.camera = cpu.reg_read(lisa.UC_X86_REG_EAX)
        assert self.camera
        lisa.run(cpu, 0x446ca0, 2000, 2000, 11)
        cpu.mem_write(self.camera+60, words(0))
        cpu.mem_write(self.camera, struct.pack('<3d', 1000., 1100., 800.))
        cpu.mem_write(self.camera+112, words(1000, 1000, 1000, 0))
        cpu.mem_write(lisa.TEXTURE, (ART/'MENUCAR.TEX').read_bytes())
        cpu.mem_write(lisa.TABLE, (ART/'MENU.TAB').read_bytes())
        cpu.mem_write(lisa.SHADE, (ART/'MENU.COL').read_bytes()[8:])
        sheets, = struct.unpack('<I', cpu.mem_read(0x63c5c8, 4))
        cpu.mem_write(sheets, words(lisa.TEXTURE))
        lisa.run(cpu, 0x447280, sheets, 500, 0, 0, 64, 64, 100, lisa.TABLE, lisa.SHADE)
        plc = (ART/'MENUCAR.PLC').read_bytes()
        self.ids = [row[1] for row in struct.iter_unpack('<5i', plc[4:])]
        cpu.mem_write(PLACEMENTS, plc)
        cpu.mem_write(MESH, (ART/'MENUCAR.MSH').read_bytes())
        for addr, pointer in ((0x4be604, PLACEMENTS), (0x4be570, MODELS), (0x4be818, self.camera),
                              (0x4be840, lisa.FRAME), (0x4be610, lisa.TABLE), (0x4be730, 0)):
            cpu.mem_write(addr, words(pointer))
        for i, row in enumerate(struct.iter_unpack('<5i', plc[4:])):
            obj = MODELS+32*i
            cpu.mem_write(obj+4, words(1000, 1000, 1000))
            lisa.run(cpu, 0x446d90, obj, MESH+4*row[0], 0, 0, 0, -1, 0)
        self.draws = self.poses = self.triangles = 0

    def install(self, cpu, sprite, write):
        self.write = write
        data = (ART/'BILAR.PIC').read_bytes()
        self.banners = [sprite(data, 846+i*11346, 186, 61, 186, 0x5d00, 0x1e80) for i in range(11)]
        write(0x4be800, sprite((ART/'CAR_SEL.PIC').read_bytes(), 846, 255, 74, 255))
        cpu.mem_write(0x40c5a0, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, self.draw, begin=0x40c5a0, end=0x40c5a0)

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

    def draw(self, page, address, size, user):
        sp = page.reg_read(UC_X86_REG_ESP)
        args = struct.unpack('<6I', page.mem_read(sp+4, 24))
        cpu = self.raster
        cpu.mem_write(lisa.FRAME, bytes(page.mem_read(FRAME, 64000)))
        # Run the complete Windows draw before reading any Linux packets.
        lisa.run(cpu, 0x40c5a0, *args)
        assert cpu.reg_read(lisa.UC_X86_REG_EAX) == 0
        model, cx, cy, angle, y, z, count = map(int, self.stream.readline().split())
        assert args[0] == model
        assert cpu.mem_read(self.camera+8, 16) == struct.pack('<dd', y, z)
        pos = MODELS+32*self.ids.index(model)+20
        assert cpu.mem_read(pos, 4) == words(angle)
        base, secondary = struct.unpack('<II', cpu.mem_read(CONTEXT+4, 8))
        assert base == secondary and base-lisa.FRAME == (cy-100)*320 + cx-160
        self.poses += 1
        commands, = struct.unpack('<I', cpu.mem_read(CONTEXT, 4))
        pointers = struct.unpack(f'<{count+1}I', cpu.mem_read(commands, (count+1)*4))
        assert not pointers[-1] and all(pointers[:-1]), (self.poses, model, count)
        for ptr in pointers[:-1]:
            op, offset, lookup, *data = map(int, self.stream.readline().split())
            assert op in (17, 20) and lookup == 0, (op, lookup)
            if op == 17:
                command, *xy, uv, texture = struct.unpack('<9i', cpu.mem_read(ptr, 36))
                expected = (command, texture, *xy, *struct.unpack('<6i', cpu.mem_read(uv, 24)))
                data = [v for j, v in enumerate(data) if j >= 9 or j % 3 != 2]
            else:
                expected = struct.unpack('<17i', cpu.mem_read(ptr, 68))
            actual = (op, lisa.TEXTURE+offset, *data)
            assert actual == expected, (self.poses, model, actual, expected)
        page.mem_write(FRAME, bytes(cpu.mem_read(lisa.FRAME, 64000)))
        self.draws += bool(count)
        self.triangles += count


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
    assert (cars.poses, cars.draws, cars.triangles) == (1740, 1716, 129847)
    print(f'Matched {len(rows)} car-selection frames, {cars.poses} poses, '
          f'{cars.draws} Windows raster passes and {cars.triangles} triangles.')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else ROOT/'port/build-san/rd_camera_tests')
