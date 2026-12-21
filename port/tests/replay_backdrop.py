"""Replay the retail PSQ sequence through the original packet builder and rasterizer."""
import os
from pathlib import Path
import struct
import tempfile
import subprocess
from replay_lisa import (ROOT, ASSETS, FRAME, LIST, COMMANDS, SHADE, TABLE, TEXTURE, TRANSPARENT,
                         CTX, UC_X86_REG_ESI, machine, run, words, pefile, load_target)

DATA = ASSETS.parent / 'BALTAZAR/DATA'
ROWS, TRIANGLES, QUADS, POINTS = 0xd00000, 0xd10000, 0xd20000, 0xd30000
PFM = 0xe00000


def original():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.mem_map(ROWS, 0x700000)
    cpu.mem_write(0x4c4c50, words(ROWS))
    cpu.mem_write(0x4c4c58, words(QUADS, LIST, POINTS, TRIANGLES, SHADE, TRANSPARENT))
    cpu.mem_write(0x4c4cac, words(COMMANDS))
    cpu.mem_write(SHADE, (ASSETS / 'CANADA/CANADA.SHD').read_bytes())
    cpu.mem_write(TRANSPARENT, bytes(range(256)) + b''.join(bytes([i])*256 for i in range(1, 256)))
    cpu.mem_write(TABLE, (DATA / 'MENU.TAB').read_bytes())
    start = TEXTURE
    for name in ('CANADA', 'CARS', 'DIVSPR', 'LIGHT', 'SMOKE', 'DARKSMOK', 'BOOM', 'EXSMOKE'):
        data = (DATA / f'TEXTURES/{name}.TEX').read_bytes()[:0x100000]
        cpu.mem_write(start, data)
        start += (len(data) + 65535) // 65536 * 65536
    blob = (DATA / 'TEST.PFM').read_bytes()
    cpu.mem_write(PFM, blob)
    i = row = 0
    while i < len(blob):
        tag, size = struct.unpack_from('<4sI', blob, i)
        i += 8
        if tag == b'li01':
            points, count = PFM + i, size // 4
        elif tag == b'li00':
            cpu.mem_write(ROWS + row * 12, words(PFM+i, points, count))
            row += 1
        elif tag == b'li02':
            for j, (*uv, page) in enumerate(struct.iter_unpack('<6HI', blob[i:i+size])):
                cpu.mem_write(TRIANGLES + 28*j, words(*uv, TEXTURE + page*65536))
        elif tag == b'li03':
            for j, (*coords, page, lookup) in enumerate(struct.iter_unpack('<hh6H', blob[i:i+size])):
                cpu.mem_write(QUADS + 32*j, words(*(v*256 for v in coords), TEXTURE + page*65536,
                                                  (SHADE, TRANSPARENT)[lookup]))
        i += size
    return cpu


def main():
    cpu = original()
    frames = [i for start, count, _ in struct.iter_unpack('<iii', (DATA / 'DEFAULT.PSQ').read_bytes())
              for i in range(start, start+count)]
    assert len(frames) == 1124
    elapsed = [58, 1] + [60]*len(frames)
    output = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--backdrop'],
                                     input=' '.join(map(str, elapsed)).encode())
    assert len(output) == len(elapsed)*64000 and not any(output[:64000])
    for n, frame in enumerate(frames + [0], 1):
        run(cpu, 0x410440, frame)
        cpu.reg_write(UC_X86_REG_ESI, CTX)
        run(cpu, 0x44f0e9)
        expected = cpu.mem_read(FRAME, 64000)
        actual = output[n*64000:(n+1)*64000]
        if actual != expected:
            differences = [i for i in range(64000) if expected[i] != actual[i]]
            raise AssertionError((n, frame, len(differences), differences[:8]))
    # The system picture contributes four 20x20 tiles over the backdrop.
    system = (ASSETS.parent / 'N_SYSGFX.PIC').read_bytes()[846:]
    shade = (DATA / 'MENU.TAB').read_bytes()
    # Check actual menu cadence and composition outside the foreground art.
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        for tick in (4, 5, 8, 9, 63, 101, 160):
            image = Path(tmp) / f'{tick}.tga'
            subprocess.run([ROOT / 'port/build-san/rd_headless', '--ticks', str(tick),
                            '--tap', '28', '--frame-out', image], check=True)
            pixels = image.read_bytes()[786:]
            start = (tick-1)*16*17//1000 * 64000
            expected = bytearray(output[start:start+64000])
            # Five main-page rows at y=72. Check both edges of the half-open
            # shading rectangle where there are no labels or panel tiles.
            for y in range(60, 180):
                for x in (0, 1, 318, 319):
                    offset = y*320 + x
                    if 68 <= y < 168 and x < 319:
                        expected[offset] = shade[expected[offset]]
                    assert pixels[offset] == expected[offset], (tick, x, y)
            for tile in range(4):
                x, y = (tile % 2) * 300, (tile // 2) * 180
                for row in range(20):
                    for col in range(20):
                        texel = system[(tile*20+row)*256 + 236+col]
                        offset = (y+row)*320 + x+col
                        expected[offset] = shade[texel*256 + expected[offset]]
                        assert pixels[offset] == expected[offset], (tick, tile, row, col)
            assert pixels[-6400:] == expected[-6400:], tick
    print('Matched 1,124 Windows backdrop frames and loop restart.')


if __name__ == '__main__':
    main()
