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


def check_sizes(cpu, chunks):
    header = 0xd40001
    cpu.mem_write(0x4c4ca8, words(0))
    cpu.mem_write(0x4c4c54, words(0))
    expected = []
    for tag, length in chunks:
        cpu.mem_write(header, words(0, length))
        run(cpu, (0x4101f0, 0x410210)[tag], header)
        expected.extend(int.from_bytes(cpu.mem_read(addr, 4), 'little', signed=True)
                        for addr in (0x4c4ca8, 0x4c4c54))
    output = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--script-sizes'],
                                     input=''.join(f'{t} {n}\n' for t, n in chunks), text=True)
    assert list(map(int, output.split())) == expected
    return expected[-2:]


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
    # Stub only Mem_Alloc. Both table parsers execute in the Windows image.
    allocation, pages, blends = 0xd50000, 0xd50100, 0xd50200
    cpu.mem_write(0x45ae10, b'\xa1' + words(allocation) + b'\xc3')
    cpu.mem_write(pages, words(*(TEXTURE + i*65536 for i in range(31))))
    cpu.mem_write(blends, words(SHADE, TRANSPARENT))
    def compare_records(kind, records):
        # Use identity lookups for a direct comparison of every expanded word.
        source, dest, identity = 0xd60001, 0xd70000, 0xd80000
        cpu.mem_write(identity, words(*range(31)))
        cpu.mem_write(allocation, words(dest))
        cpu.mem_write(source, words(0, len(records)) + records)
        if kind == 2:
            run(cpu, 0x410230, source, identity)
        else:
            run(cpu, 0x410330, source, identity, identity)
        tagged = b''.join(bytes([kind]) + records[j:j+16] for j in range(0, len(records), 16))
        output = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--script-tables'],
                                         input=tagged)
        assert output == cpu.mem_read(dest, len(records)//16 * (28 if kind == 2 else 32))

    chunks = []
    i = row = 0
    while i < len(blob):
        tag, size = struct.unpack_from('<4sI', blob, i)
        i += 8
        if tag in (b'li00', b'li01'):
            chunks.append((int(tag == b'li01'), size))
        if tag == b'li01':
            points, count = PFM + i, size // 4
        elif tag == b'li00':
            cpu.mem_write(ROWS + row * 12, words(PFM+i, points, count))
            row += 1
        elif tag == b'li02':
            extra = b''.join(struct.pack('<6HI', 0, 1, 2, 32767, 32768, 65535, page)
                             for page in (30, 31, 0xffffffff))
            compare_records(2, blob[i:i+size] + extra)
            cpu.mem_write(allocation, words(TRIANGLES))
            run(cpu, 0x410230, PFM + i - 8, pages)
        elif tag == b'li03':
            extra = struct.pack('<hh6H', -32768, 32767, 0, 1, 32768, 65535, 30, 1)
            compare_records(3, blob[i:i+size] + extra)
            cpu.mem_write(allocation, words(QUADS))
            run(cpu, 0x410330, PFM + i - 8, pages, blends)
        i += size
    check_sizes(cpu, [(tag, n) for tag in range(2) for n in
                      (0, 1, 0xffffffff, 0x80000001, 0x40000000, 0x15555556, 0x15555555, 0x3fffffff)])
    assert check_sizes(cpu, chunks) == [49986, 8840]
    return cpu


def check_lines(cpu):
    # Retail PFM does not use line groups or the skipped seven-byte records.
    points = struct.pack('<8h', 80, 160, 1600, 800, 3200, 2400, 160, 800)
    commands = (bytes([13, 2]) + b'\xff'*14 + bytes([11, 2]) +
                struct.pack('<HHBHHB', 0, 1, 73, 2, 3, 195) + bytes([255]))
    cpu.mem_write(PFM, points + commands)
    cpu.mem_write(ROWS, words(PFM + len(points), PFM, 4))
    cpu.mem_write(FRAME, bytes(64000))
    run(cpu, 0x410440, 0)
    cpu.reg_write(UC_X86_REG_ESI, CTX)
    run(cpu, 0x44f0e9)
    expected = cpu.mem_read(FRAME, 64000)
    assert 195 in expected
    assert cpu.mem_read(LIST, 12) == words(COMMANDS, COMMANDS + 36, 0)
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        root = Path(tmp) / 'build/port-assets/data'
        model = root / 'BALTAZAR/DATA'
        model.mkdir(parents=True)
        (root / 'LEVELS').symlink_to(ASSETS)
        for asset in ('TEXTURES', 'MENU.TAB'):
            (model / asset).symlink_to(DATA / asset)
        (model / 'DEFAULT.PSQ').write_bytes(words(0, 1, 0))
        (model / 'TEST.PFM').write_bytes(b'li01' + words(len(points)) + points +
                                         b'li00' + words(len(commands)) + commands + b'lixx' + words(0))
        output = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--backdrop'],
                                         cwd=tmp, input=b'60')
        assert output == expected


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
    check_lines(cpu)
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
