"""Replay the retail PSQ sequence through the original packet builder and rasterizer."""
import os
from pathlib import Path
import struct
import tempfile
import subprocess
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP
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
    cpu.mem_write(TABLE, (DATA / 'MENU.TAB').read_bytes())
    cpu.mem_write(0x4be898, words(TEXTURE-3))
    cpu.mem_write(0x4be804, words(SHADE-5))

    def file_service(vm, address, size, user):
        path, dest, length, offset = struct.unpack('<4I', vm.mem_read(vm.reg_read(UC_X86_REG_ESP)+4, 16))
        name = bytes(vm.mem_read(path, 50)).split(b'\0')[0].decode().replace('\\', '/').upper()
        assert name.startswith('BALTAZAR/DATA/TEXTURES/') or name == 'LEVELS/CANADA/CANADA.SHD'
        data = (ASSETS.parent / name).read_bytes()
        if address == 0x457420:
            assert offset == 0 and length <= len(data)
            vm.mem_write(dest, data[:length])
        vm.reg_write(UC_X86_REG_EAX, len(data))

    for address in (0x457630, 0x457420):
        cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, file_service, begin=address, end=address)
    run(cpu, 0x40cd60)
    run(cpu, 0x40ce00)
    assert cpu.mem_read(0x4be660, 120) == words(*(TEXTURE+i*65536 for i in range(29)), 0)
    assert cpu.mem_read(0x4be860, 12) == words(SHADE, TRANSPARENT, 0)
    blob = (DATA / 'TEST.PFM').read_bytes()
    cpu.mem_write(PFM, blob)
    # Run the complete model loader, controlling only pool allocation.
    allocations = {1597*28: TRIANGLES, 59*32: QUADS, 49986//4: LIST, 49986: COMMANDS,
                   8840: POINTS, 1124*12: ROWS}

    def allocate(vm, address, size, user):
        length, = struct.unpack('<I', vm.mem_read(vm.reg_read(UC_X86_REG_ESP)+8, 4))
        vm.reg_write(UC_X86_REG_EAX, allocations.pop(length))

    cpu.mem_write(0x45ad80, b'\x31\xc0\xc3')
    cpu.mem_write(0x45ae10, b'\xc3')
    service = cpu.hook_add(UC_HOOK_CODE, allocate, begin=0x45ae10, end=0x45ae10)
    run(cpu, 0x40ffe0, PFM, 0x4be660, 0x4be860)
    assert not allocations and cpu.reg_read(UC_X86_REG_EAX) == 1124
    cpu.hook_del(service)
    assert cpu.mem_read(0x4c4c58, 24) == words(QUADS, LIST, POINTS, TRIANGLES, SHADE, TRANSPARENT)
    assert cpu.mem_read(0x4c4cac, 4) == words(COMMANDS)
    # Replay the record parsers separately with identity page tables.
    cpu.hook_add(UC_HOOK_CODE, lambda vm, *_: vm.reg_write(UC_X86_REG_EAX, 0xd70000),
                 begin=0x45ae10, end=0x45ae10)

    def compare_records(kind, records):
        # Use identity lookups for a direct comparison of every expanded word.
        source, dest, identity = 0xd60001, 0xd70000, 0xd80000
        cpu.mem_write(identity, words(*range(31)))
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
            assert cpu.mem_read(ROWS + row * 12, 12) == words(PFM+i, points, count)
            row += 1
        elif tag == b'li02':
            extra = b''.join(struct.pack('<6HI', 0, 1, 2, 32767, 32768, 65535, page)
                             for page in (30, 31, 0xffffffff))
            compare_records(2, blob[i:i+size] + extra)
            cpu.mem_write(0x4c4c64, words(TRIANGLES))
        elif tag == b'li03':
            extra = struct.pack('<hh6H', -32768, 32767, 0, 1, 32768, 65535, 30, 1)
            compare_records(3, blob[i:i+size] + extra)
            cpu.mem_write(0x4c4c58, words(QUADS))
        i += size
    check_sizes(cpu, [(tag, n) for tag in range(2) for n in
                      (0, 1, 0xffffffff, 0x80000001, 0x40000000, 0x15555556, 0x15555555, 0x3fffffff)])
    assert check_sizes(cpu, chunks) == [49986, 8840]
    sequence = (DATA / 'DEFAULT.PSQ').read_bytes()
    cpu.mem_write(0xd90000, sequence)
    cpu.mem_write(0x403e70, b'\xc3')  # Menu_UpdateAudio
    for addr, value in ((0x4be5dc, 0), (0x4be75c, 0), (0x4be760, len(sequence)), (0x4be630, 0xd90000),
                        (0x4be610, TABLE), (0x4be81c, FRAME), (0x4be730, 0)):
        cpu.mem_write(addr, words(value))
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



def compare_packets(cpu, trace, triangles, quads, frame):
    sequence, offset, count = struct.unpack_from('<3I', trace)
    assert cpu.mem_read(0x4be5dc, 4) == words(sequence)
    assert cpu.mem_read(0x4be75c, 4) == words(offset)
    assert cpu.mem_read(0x498730, 32) == words(LIST, FRAME, FRAME, TABLE, 0, 0, 319, 199)
    pointers = struct.unpack(f'<{count+1}I', cpu.mem_read(LIST, 4*(count+1)))
    assert pointers[-1] == 0
    data = cpu.mem_read(COMMANDS, 48*count)
    pos = 0
    for i, ptr in enumerate(pointers[:-1]):
        assert ptr == COMMANDS+pos
        op = data[pos]
        size = {7: 36, 11: 36, 15: 48, 17: 36, 18: 40, 19: 36}[op]
        packet = struct.unpack_from(f'<{size//4}I', data, pos)
        pos += size
        color = shading = page = lookup = 0
        uv, matrix = (0,)*6, (0,)*4
        if op == 7:
            assert packet[2] == ptr+20 and packet[6:8] == (0, 0)
            xy = packet[3:5] + (0,)*4
            q = struct.unpack_from('<8I', quads, packet[1]-QUADS)
            uv = q[2:6] + (0, 0)
            page, lookup = q[6:]
            matrix = (*q[:2], packet[5], packet[8])
        elif op in (11, 15):
            xy = packet[1:3] + packet[4:6] + (packet[7:9] if op == 15 else (0, 0))
            color, shading = packet[-2:]
        else:
            xy = packet[1:7]
            if op == 19:
                color, lookup = packet[7:]
            else:
                uv = struct.unpack_from('<6I', triangles, packet[7]-TRIANGLES)
                page = packet[8]
                if op == 18:
                    lookup = packet[9]
        if page:
            assert (page-TEXTURE) % 65536 == 0
            page = (page-TEXTURE)//65536
        lookup = {0: 0, SHADE: 3, TRANSPARENT: 1}[lookup]
        expected = (op, *xy, color, shading, page, lookup, *uv, *matrix)
        actual = struct.unpack_from('<21I', trace, 12+84*i)
        assert expected == actual, (frame, i, expected, actual)
    return count


def main():
    cpu = original()
    frames = [i for start, count, _ in struct.iter_unpack('<iii', (DATA / 'DEFAULT.PSQ').read_bytes())
              for i in range(start, start+count)]
    assert len(frames) == 1124
    elapsed = [58, 1] + [60]*len(frames)
    trace = memoryview(subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--backdrop-trace'],
                                               input=' '.join(map(str, elapsed)).encode()))
    assert trace[:4] == words(1124)
    for i in range(1124):
        command, points, count = struct.unpack('<3I', cpu.mem_read(ROWS+i*12, 12))
        assert struct.unpack_from('<3I', trace, 4+i*12) == (command-PFM, points-PFM, count)
    trace = trace[4+1124*12:]
    assert trace[:4] == words(29)
    trace = trace[4:]
    for addr in [TEXTURE+i*65536 for i in range(29)] + [SHADE, TRANSPARENT]:
        assert trace[:65536] == cpu.mem_read(addr, 65536), hex(addr)
        trace = trace[65536:]
    assert not any(trace[:64012])
    output = bytearray(trace[12:64012])
    trace = trace[64012:]
    triangles = cpu.mem_read(TRIANGLES, 1597*28)
    quads = cpu.mem_read(QUADS, 59*32)
    total = 0
    for n, frame in enumerate(frames + [0], 1):
        run(cpu, 0x40c740)
        count = compare_packets(cpu, trace, triangles, quads, frame)
        total += count
        start = 12+84*count
        actual = trace[start:start+64000]
        output.extend(actual)
        trace = trace[start+64000:]
        expected = cpu.mem_read(FRAME, 64000)
        if actual != expected:
            differences = [i for i in range(64000) if expected[i] != actual[i]]
            raise AssertionError((n, frame, len(differences), differences[:8]))
    assert not trace
    print(f'Matched {total} commands and 1,125 Windows script cursors.')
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
