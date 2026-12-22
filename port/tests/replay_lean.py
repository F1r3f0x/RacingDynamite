"""Compare live car body angles and front-wheel vertices with IGN_WIN.EXE."""
import itertools
import math
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP, UC_X86_REG_FPCW
from replay_road import ROOT, STACK, STOP, pefile, load_target
from replay_video_modes import SceneOracle
from race_viewport.scene import PROJ_W, PROJ_H

RACER = 0x920000
BIN = ROOT / 'port/build-san'


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x40000)

    def word(address, value):
        cpu.mem_write(address, struct.pack('<i', value))

    def call(address, end=STOP):
        cpu.mem_write(STACK, struct.pack('<II', STOP, 0))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(address, end, count=50000)
        assert cpu.reg_read(UC_X86_REG_EIP) == end

    word(0x6192f0, 1)
    word(0x5daffc, RACER)
    word(0x552ffc, 0x925000)
    cpu.mem_write(RACER + 0xc8, struct.pack('<4d', .97, .97, 35, 20))
    # The second vertex starts 20 bytes into the 200-byte per-racer slot.
    word(0x925000, 7)
    word(0x552d80, 65535)
    word(0x552f5c, 65535)
    mesh = struct.pack('<35i', 4, 4, 15, -10, 10, 15, -25, 10, 15, -40, 10, 15, -55, 10,
                       11, 0, 1, 244, 11, 1, 2, 244, 11, 2, 3, 244,
                       7, 3, 0, 0x7500, 0x1f00, 0x9400, 0, 65535*50, 65535*50)
    cpu.mem_write(0x527f80, mesh)
    attachments = [mesh]
    rows, refs, attachment_rows = [], [], []
    scene = SceneOracle(ROOT)
    displays = {}
    for width, height in ((320, 200), (640, 480), (800, 600)):
        result = scene.observe(None, 'retail', width=width, height=height, control=0x27f)
        writes = {e[1]: e[3] for e in result['accesses'] if e[0] == 'w'}
        displays[width, height] = writes[PROJ_W], writes[PROJ_H]
    for dx, dz, yaw, lean, roll in itertools.product(
            [-1, -.3, 0, 1], [-1, .25, 1], [0, .75, 3, 5.8], [-36, 0, 36], [-3599, 0, 3599]):
        row = [dx, dz, .05, -.05, yaw, lean, -lean, -.3, .2, 10, roll]
        rows.append(' '.join(map(str, row)))
        offsets = [0x18, 0x28, 0x30, 0x40, 0xf8, 0xb8, 0xc0, 0x108, 0x110, 0x584, 0x58c]
        for off, val in zip(offsets, row, strict=True):
            cpu.mem_write(RACER + off, struct.pack('<d', val))
        width, height = list(displays)[len(refs) % 3]
        px, py = displays[width, height]
        word(PROJ_W, px)
        word(PROJ_H, py)
        attachment_rows.append(f'{width} {height} {rows[-1]}')
        call(0x423f70)
        attachments.append(bytes(cpu.mem_read(0x527f80, 140)))
        call(0x435350, 0x432f20)  # Stop at the splash call after smoothing.
        refs.append([struct.unpack('<d', cpu.mem_read(RACER + off, 8))[0]
                     for off in (0xb8, 0xc0, 0x584, 0x58c)])
    lines = subprocess.check_output([BIN/'rd_dynamics_tests', '--lean'],
                                    input='\n'.join(rows), text=True).splitlines()
    for case, ref, line in zip(rows, refs, lines, strict=True):
        for a, b in zip(ref, map(float, line.split()), strict=True):
            assert math.isclose(a, b, abs_tol=1e-10, rel_tol=1e-13), (case, ref, line)

    output = subprocess.check_output([BIN/'rd_scene_tests', '0', '--attachment'],
                                     input='\n'.join(attachment_rows).encode())
    assert len(output) == 140 * len(attachments)
    for i, expected in enumerate(attachments):
        actual = output[i*140:(i+1)*140]
        assert actual == expected, (i, struct.unpack('<35i', actual), struct.unpack('<35i', expected))
    print(f'Matched {len(rows)} Windows model 7 attachment updates')

    ticks, angles = [], []
    for prior, delta, spin in itertools.product((0., .5, 1.), (0., .5, 1., 1.25, 3.5), (0, 1)):
        values = (.25, -.125, .4, -.6, .05, -.02)
        ticks.append(' '.join(map(str, (prior, delta, spin, *values))))
        word(RACER + 0x554, spin)
        for off, value in zip((0x108, 0x110, 0xb8, 0xc0, 0x584, 0x58c), values):
            cpu.mem_write(RACER + off, struct.pack('<d', value))
        remaining = prior + delta
        while remaining > 1:
            call(0x435350, 0x432f20)
            remaining -= 1
        angles.append((remaining, *struct.unpack('<2d', cpu.mem_read(RACER + 0x584, 16))))
    word(RACER + 0x554, 0)
    output = subprocess.check_output([BIN/'rd_dynamics_tests', '--visual-ticks'],
                                     input='\n'.join(ticks), text=True)
    for case, ref, line in zip(ticks, angles, output.splitlines(), strict=True):
        for a, b in zip(ref, map(float, line.split()), strict=True):
            assert math.isclose(a, b, abs_tol=1e-10, rel_tol=1e-13), (case, ref, line)
    print(f'Matched {len(ticks)} visual tick and spin cases')

    # Suppress spatial relinking while the original transforms its wheel buffers.
    word(0x54f930, 1)
    cpu.mem_write(0x446f30, bytes.fromhex("31 c0 c3"))  # Wheel grid update returns success.
    word(0x5db02c, 0x926000)
    word(0x552fbc, 0x927000)
    word(0x552f20, 0x928000)
    word(0x563da4, 0x929000)
    word(0x925000, 7)
    word(0x552f70, 0x92a000)
    word(0x553788, 0x92b000)
    count = 0
    lines = subprocess.check_output([BIN/'rd_scene_tests', '0', '--wheels'], text=True).splitlines()
    assert len(lines) == 12
    for line in lines:
        angle, j, ox, oz, *data = map(int, line.split())
        cpu.mem_write(RACER + 0xb0, struct.pack('<d', angle))
        slot = 7*4+j
        word(0x929000 + slot*12, len(data)//4)
        base = 0x930000 + j*0x1000
        word(0x552e60 + slot*4, base)
        word(0x5533b0 + slot*4, ox)
        word(0x553300 + slot*4, oz)
        for i in range(len(data)//4):
            cpu.mem_write(base+8+i*12, struct.pack('<iii', data[4*i], 0, data[4*i+1]))
        call(0x43d540)
        for i in range(len(data)//4):
            x, _, z = struct.unpack('<iii', cpu.mem_read(0x5537d0+j*0x820+8+i*12, 12))
            assert [x,z] == data[4*i+2:4*i+4], (angle, j, i, x, z, data[4*i:4*i+4])
            count += 1
    # Compare the actual bound streams, including unchanged polygon records.
    header, raw = subprocess.check_output([BIN/'rd_scene_tests', '0', '--crush']).split(b'\n', 1)
    offsets = list(map(int, header.split()))
    length = len(raw)//2
    original, changed = raw[:length], raw[length:]
    cpu.mem_write(0x447070, bytes.fromhex('31 c0 c3'))  # mesh publication
    cpu.mem_write(0x43e710, bytes.fromhex('31 c0 c3'))  # audio
    word(0x5db000 + 7*4, 0x930000)
    vertices, faces = struct.unpack_from('<II', original)
    pos = 8 + vertices*12 + faces*44
    cpu.mem_write(0x930000, original[:pos])
    call(0x4269a0)
    assert changed[:pos] == cpu.mem_read(0x603ae0, pos)
    word(RACER + 0x558, 1)
    for j in range(4):
        slot = 7*4+j
        ox, oz = offsets[2*j:2*j+2]
        n, faces = struct.unpack_from('<II', original, pos)
        word(0x929000 + slot*12, n)
        base = 0x930000 + j*0x1000
        word(0x552e60 + slot*4, base)
        word(0x5533b0 + slot*4, ox)
        word(0x553300 + slot*4, oz)
        for i in range(n):
            x, y, z = struct.unpack_from('<iii', original, pos+8+i*12)
            cpu.mem_write(base+8+i*12, struct.pack('<iii', x-ox, y, z-oz))
        call(0x43d540)
        assert changed[pos+8:pos+8+n*12] == cpu.mem_read(0x5537d0+j*0x820+8, n*12)
        pos += 8 + n*12 + faces*44
    assert pos == length
    print(f'Matched flattened body ({vertices} vertices), all four wheels and recovery.')
    print(f'Matched {len(rows)} Windows body angle cases and {count} front-wheel vertices')


if __name__ == '__main__':
    main()
