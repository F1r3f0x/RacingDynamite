"""Compare Linux scene packets, triangle calls and indexed frames with Windows."""
import random
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_FPCW
from replay_lisa import (ROOT, COMMANDS, LIST, CTX, FRAME, TABLE, SHADE, TRANSPARENT, TEXTURE, UC_X86_REG_ESI,
                         UC_X86_REG_ESP, machine, pefile, load_target, run, words)



def tables():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    # Dump in RdRasterState order, excluding the host-specific scratch pointers.
    regions = ((0x49ca3c, 602), (0x4b3cd6, 2), (0x4ba41c, 2), (0x4afd80, 2),
               (0x4b6498, 17), (0x4b6448, 17), (0x4b6318, 1), (0x49d3a8, 15002))
    dimensions = [(320, 200), (640, 480), (800, 600), (1400, 600), (1401, 600),
                  (320, 601), (1, 1), (0, 0), (-3, 0), (-2147483648, -1), (320, 200)]
    cases = [(bridge, w, h, mode) for mode in (0, -1, 8) for bridge in (0, 1, 2) for w, h in dimensions]
    data = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--tables'],
                                   input=''.join(' '.join(map(str, row))+'\n' for row in cases).encode())
    pos = 0
    for case in cases:
        bridge, w, h, mode = case
        if bridge:
            run(vm, 0x43e6a0 if bridge == 1 else 0x402be0, w, h, mode)
        else:
            vm.reg_write(UC_X86_REG_EAX, w)
            vm.reg_write(UC_X86_REG_EBX, h)
            vm.reg_write(UC_X86_REG_ESI, mode)
            run(vm, 0x44f070)
        assert data[pos:pos+4] == words(vm.reg_read(UC_X86_REG_EAX)), case
        pos += 4
        for address, count in regions:
            end = pos + count*4
            assert data[pos:end] == vm.mem_read(address, count*4), (case, hex(address))
            pos = end
    assert pos == len(data)
    print(f'Matched {len(cases)} Windows raster initializations including repeated and rejected modes.')


def emitters():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vertices, polygon, obj, cursor, packet, buckets = (0x960000, 0x961000, 0x962000, 0x963000, 0x964000, 0x966000)
    for address, value in ((0x50dd8c, vertices), (0x50dd28, obj), (0x63b5e8, buckets), (0x63b5f0, SHADE)):
        vm.mem_write(address, words(value))

    def read(address):
        return int.from_bytes(vm.mem_read(address, 4), 'little')

    rng = random.Random(0x44d470)
    inputs, expected = [], []
    for op, entry in ((1, 0x44b5e0), (2, 0x44dbb0), (11, 0x44d3a0), (12, 0x44b690), (13, 0x44d470)):
        for material in (-32768, 0, 99, 100, 32767):
            for i in range(64):
                z0 = (199, 200, 201, 31999, 32000, 32001, 490, 491)[i] if i < 8 else rng.randrange(80000)
                z1 = 200 if i < 3 else rng.randrange(80000)
                header = (rng.getrandbits(24) << 8) | op
                xyz = [rng.getrandbits(32) for _ in range(6)]
                xyz[2], xyz[5] = z0, z1
                payload = [rng.getrandbits(32) for _ in range(3)]
                inputs.append((header, material, SHADE, *xyz, *payload))
                vm.mem_write(0x50dddc, words(polygon))
                vm.mem_write(0x4cdc84, words(cursor))
                vm.mem_write(cursor, words(packet, 0, 0))
                vm.mem_write(packet, b'\xab'*40)
                vm.mem_write(obj+30, struct.pack('<h', material))
                vm.mem_write(vertices, words(*xyz))
                vm.mem_write(polygon, words(header, 0, *([] if op < 11 else [1]), *payload))
                run(vm, entry)
                assert read(0x50dddc) == polygon + (12 if op < 11 else 24 if op == 13 else 16)
                size, bucket = 0, -1
                if read(0x4cdc84) != cursor:
                    assert read(0x4cdc84) == cursor + 8
                    size = read(cursor+8) - packet
                    bucket = vm.mem_read(buckets, 24000).find(words(cursor)) // 4
                    assert 0 <= bucket < 6000
                    vm.mem_write(buckets + 4*bucket, words(0))
                expected.append((size, bucket, *struct.unpack('<10I', vm.mem_read(packet, 40))))
    output = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--emit'], text=True,
                                     input=''.join(' '.join(map(str, row))+'\n' for row in inputs))
    for row, line, want in zip(inputs, output.splitlines(), expected, strict=True):
        assert tuple(map(int, line.split())) == want, (row, line, want)
    print(f'Matched {len(inputs)} Windows point and line emission decisions, packets and depth buckets.')



def opaque():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vm.reg_write(UC_X86_REG_FPCW, 0x27f)
    vertices, polygon, obj, cursor, packet, buckets = (0x960000, 0x961000, 0x962000, 0x963000, 0x964000, 0x966000)
    camera, mips = 0x970000, 0x971020
    for address, value in ((0x50dd8c, vertices), (0x50dd28, obj), (0x63b5e8, buckets),
                           (0x63c5f0, camera), (0x4cdc28, mips)):
        vm.mem_write(address, words(value))

    def read(address):
        return int.from_bytes(vm.mem_read(address, 4), 'little')

    inputs, expected, seen = [], [], set()
    runs = 0
    clip = (4096, 768, 73728, 47616)
    vm.mem_write(0x49ca2c, words(*clip))
    rng = random.Random(0x44b480)
    for case in range(32):
        mode, batch, reset, expanded, extended = ((case >> j) & 1 for j in range(5))
        op = 21 if extended else 17
        flags = {0x44c2e0: 0, 0x44c610: 1, 0x44dc60: 3, 0x44bb90: 4 | reset,
                 0x44e1b0: 7, 0x44d550: 8 | reset | (batch << 2), 0x44e900: 15}
        vm.mem_write(camera+0x58, words(batch))
        vm.mem_write(0x49c9b4, words(mode))
        vm.mem_write(0x49c9ac, words(reset))
        for j in range(5):
            vm.mem_write(mips-20+4*j, words((j+1) << 20))
        for j in range(4):
            vm.mem_write(mips+16*j, words((j+6 if expanded else 1) << 20))
        for i in range(384):
            bias = (-2147483648, -1, 0, 44, 2147483647)[i % 5]
            vm.mem_write(camera+0x88, words(bias))
            vm.mem_write(camera+0x68, words(123, 456))
            run(vm, 0x44b480)
            normal, extra = (read(0x49c8e0+4*j) for j in (17, 21))
            entry = extra if extended else normal
            seen.add(entry)
            want = [flags[normal], flags[extra], *(struct.unpack('<i', vm.mem_read(a, 4))[0]
                    for a in (0x63b5e4, 0x63c5f8, camera+0x68, camera+0x6c))]
            mask = 0xffffffff if i & 1 else 0
            material = rng.choice((-1, 99, 100, 200, 210, 299, 300, 302, 303))
            total = (600, 601, 1280, 7664, 7680, 7696, 9600, 11504, 11520, 11536, 95984, 100000)[i % 12]
            xyz = [5000, 5000, 201, 5000, 12000, 202, 13000, 5000, total-403]
            if mask:
                xyz[3:6], xyz[6:9] = xyz[6:9], xyz[3:6]
            if i >= 288:
                xyz = [rng.randrange(-40000, 120000) for _ in range(9)]
            u, v = rng.randrange(65536), rng.randrange(65536)
            span = rng.choice((4, 16, 40, 80, 180)) * 256
            uv = [u, v, u+span, v, u, v+span]
            offset = rng.randrange(1024)
            inputs.append((bias, mode, batch, reset, op, material, expanded, *clip, mask, *xyz, *uv, offset))
            vm.mem_write(0x49c9a8, words(mask))
            vm.mem_write(0x50dddc, words(polygon))
            vm.mem_write(0x50dd6c, words(1))
            vm.mem_write(0x4cdc84, words(cursor))
            vm.mem_write(cursor, words(packet, 0, 0))
            vm.mem_write(obj+30, struct.pack('<h', material))
            vm.mem_write(vertices, words(*xyz))
            vm.mem_write(polygon, words(op, 0, 1, 2, *uv, offset, 0))
            run(vm, entry)
            assert read(0x50dddc) == polygon+44 and read(0x50dd6c) == 1
            if read(0x4cdc84) != cursor:
                assert read(0x4cdc84) == cursor+8
                bucket = vm.mem_read(buckets, 24000).find(words(cursor)) // 4
                assert 0 <= bucket < 6000
                vm.mem_write(buckets+4*bucket, words(0))
                code = read(packet)
                assert code in (17, 20, 22)
                texture = read(packet + (4 if code == 20 else 32))
                page = texture >> 20
                want.extend((bucket, code, (page-6)*4 if page >= 6 else -1,
                             0 if page >= 6 else page-1, texture & 0xfffff))
                if code == 20:
                    assert read(cursor+8) == packet+68
                    raw = struct.unpack('<15i', vm.mem_read(packet+8, 60))
                    assert raw[:9:3] == tuple(xyz[::3]) and raw[1:9:3] == tuple(xyz[1::3])
                    want.extend((*raw[2:9:3], *raw[9:]))
                else:
                    assert read(cursor+8) == packet+36 and read(packet+28) == polygon+16
                    assert vm.mem_read(packet+4, 24) == words(*[n for j, n in enumerate(xyz) if j % 3 != 2])
            expected.append(tuple(want))
            if i < 288 and i % 4 == 1:
                assert len(want) > 6
                # Prepend a rejected polygon. Adaptive slot 21 keeps its
                # perspective and bias while consuming the following 17.
                follow = 21 if entry == 0x44d550 else 17
                vm.mem_write(0x50dddc, words(polygon-44))
                vm.mem_write(0x50dd6c, words(3))
                vm.mem_write(0x4cdc84, words(cursor))
                vm.mem_write(cursor, words(packet, 0, 0))
                # Reject on bounds or on winding. The default extended loop
                # defers its decrement to the next iteration on bounds rejection.
                index = 3 if i & 4 else 0
                vm.mem_write(vertices+36, words(-500, -500, 201))
                vm.mem_write(polygon-44, words(op, index, index, index, *uv, offset, follow))
                vm.mem_write(polygon+44, words(17 if follow == 21 else 21))
                size = 68 if code == 20 else 36
                original = vm.mem_read(packet, size)
                vm.mem_write(packet, b'\xab'*size)
                run(vm, entry)
                assert read(0x50dddc) == polygon+44 and read(0x50dd6c) == 2
                assert read(0x4cdc84) == cursor+8 and read(cursor+8) == packet+size
                assert read(buckets+4*bucket) == cursor and vm.mem_read(packet, size) == original
                vm.mem_write(buckets+4*bucket, words(0))
                runs += 1
    assert seen == set(flags)
    output = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--opaque'], text=True,
                                     input=''.join(' '.join(map(str, row))+'\n' for row in inputs))
    for row, line, want in zip(inputs, output.splitlines(), expected, strict=True):
        assert tuple(map(int, line.split())) == want, (row, line, want)
    print(f'Matched {len(inputs)} Windows dispatch and opaque polygon decisions and {runs} batch continuations.')


def scene():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vertices, polygon, obj, cursor, packet, buckets = (0x960000, 0x961000, 0x962000, 0x963000, 0x964000, 0x966000)
    camera, mips = 0x970000, 0x971020
    for address, value in ((0x50dd8c, vertices), (0x50dd28, obj), (0x63b5e8, buckets), (0x63b5f0, SHADE),
                           (0x63c5f4, TABLE), (0x63c5b4, TRANSPARENT), (0x63c5f0, camera), (0x4cdc28, mips), (mips-20, TEXTURE)):
        vm.mem_write(address, words(value))

    def read(address):
        return int.from_bytes(vm.mem_read(address, 4), 'little')

    rng = random.Random(0x44b690)
    inputs, expected = [], []
    for op, entry in ((7, 0x44d0f0), (8, 0x44d230), (15, 0x44b770), (16, 0x44b980), (20, 0x44cf00),
                      (18, 0x44caa0), (19, 0x44cac0), (22, 0x44cae0), (23, 0x44cb00)):
        assert read(0x49c8e0 + 4*op) == entry
        sprite = op in (7, 8)
        blend = op in (18, 19, 22, 23)
        vm.reg_write(UC_X86_REG_FPCW, 0x37f if sprite else 0x27f)
        sizes = set()
        for material in (-1, 99, 100, 199, 200, 210, 299, 300, 302, 303):
            for i in range(160):
                projection = (164, 207, 425, 550)[i % 4]
                mask = 0xffffffff if i & 1 else 0
                clip = (16*256, 3*256, 288*256, 186*256)
                xyz = [rng.randrange(-40000, 120000) for _ in range(9)]
                xyz[2::3] = [rng.randrange(64000) for _ in range(3)]
                if i < 24:
                    z = (199, 200, 201, 405, 490, 491, 32000, 54000)[i//3]
                    x = (clip[0]-512, clip[2], clip[2]+1)[i%3]
                    xyz = [x, 1000, z, x, 4000, z, x+512, 1000, z]
                elif i < 48:
                    xyz[::3] = [rng.randrange(-2**31, 2**31) for _ in range(3)]
                if sprite and 48 <= i < 56:
                    # Adjacent depths around live particle bucket boundaries.
                    xyz[2] = (3120, 3159, 3160, 3161, 3199, 3200, 3201, 8000)[i-48]
                header = (rng.getrandbits(24) << 8) | op
                perspective = (i // 2) % 2
                if blend and 48 <= i < 144:
                    depth = (38, 79, 479, 480, 481, 600, 719, 720, 721, 5999, 6000, 9000)[(i-48)//8]
                    if i % 8 >= 4:
                        header = 0x4d0000 | op
                    xyz = [5000, 5000, 201, 5000, 12000, 202, 13000, 5000, depth*16-403]
                    if mask:
                        xyz[3:6], xyz[6:9] = xyz[6:9], xyz[3:6]
                payload = [rng.getrandbits(32) for _ in range(7)]
                inputs.append((header, material, *clip, projection, mask, SHADE, TABLE, TRANSPARENT, perspective, *xyz, *payload))
                vm.mem_write(0x49ca2c, words(*clip))
                vm.mem_write(0x49c9a8, words(mask))
                vm.mem_write(camera+0x84, words(projection))
                vm.mem_write(camera+0x58, words(perspective))
                vm.mem_write(0x50dddc, words(polygon))
                vm.mem_write(0x4cdc84, words(cursor))
                vm.mem_write(cursor, words(packet, 0, 0))
                vm.mem_write(packet, b'\xab'*72)
                vm.mem_write(obj+30, struct.pack('<h', material))
                vm.mem_write(vertices, words(*xyz))
                vm.mem_write(polygon, words(header, 0, *([] if sprite else [1, 2]), *payload))
                run(vm, entry)
                assert read(0x50dddc) == polygon + (36 if sprite else 44 if blend else 20)
                raw = list(struct.unpack('<18I', vm.mem_read(packet, 72)))
                size, bucket = 0, -1
                if read(0x4cdc84) != cursor:
                    assert read(0x4cdc84) == cursor + 8
                    size = read(cursor+8) - packet
                    bucket = vm.mem_read(buckets, 24000).find(words(cursor)) // 4
                    assert 0 <= bucket < 6000
                    vm.mem_write(buckets+4*bucket, words(0))
                    if sprite:
                        raw[1] -= packet
                        raw[2] -= packet
                        raw[11] = (raw[11]-TEXTURE) & 0xffffffff
                    elif blend:
                        if size == 40:
                            raw[7] -= polygon
                            raw[8] = (raw[8]-TEXTURE) & 0xffffffff
                        else:
                            raw[1] = (raw[1]-TEXTURE) & 0xffffffff
                sizes.add(size)
                expected.append((size, bucket, *raw))
        assert sizes == ({0, 40, 72} if blend else {0, {7: 68, 8: 68, 15: 48, 16: 56, 20: 36}[op]})
    output = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--scene'], text=True,
                                     input=''.join(' '.join(map(str, row))+'\n' for row in inputs))
    for row, line, want in zip(inputs, output.splitlines(), expected, strict=True):
        assert tuple(map(int, line.split())) == want, (row, line, want)
    print(f'Matched {len(inputs)} Windows triangle and billboard emissions including untouched words.')


def cases():
    rng = random.Random(0x455648)
    for i in range(256):
        x = rng.choice((-1000, 0, 80000, rng.randrange(81920)))
        y = rng.choice((0, 51199, rng.randrange(51200)))
        yield (1, x, y, rng.randrange(8192), rng.randrange(8192),
               *(rng.randrange(16384) for _ in range(4)),
               *(rng.randrange(-131072, 131073) for _ in range(4)))
    # Beyond the raster clipper's input domain, inspect only the two calls.
    for i in range(512):
        yield (0, *(rng.choice((-2**31, 2**31-1, 0, rng.randrange(-2**31, 2**31))) for _ in range(12)))


def compare(inputs, expected, width=320, height=200):
    actual = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--primitives', str(width), str(height)],
                                     input=''.join(' '.join(map(str, row))+'\n' for row in inputs).encode())
    if actual != expected:
        assert len(actual) == len(expected)
        pos = next(i for i, (a, b) in enumerate(zip(actual, expected)) if a != b)
        raise AssertionError((pos // (width*height), pos % width, pos // width % height, actual[pos], expected[pos]))




def triangles(width, height, frames):
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vm.mem_write(TABLE, bytes(((i >> 8)*37 + i*13) & 255 for i in range(65536)))
    vm.mem_write(SHADE, bytes(((i >> 8)*31 + i*11) & 255 for i in range(65536)))
    run(vm, 0x43e6a0, width, height, 0)
    # Larger frames would overlap TABLE at the default address.
    address_frame = 0xb00000
    frame = bytes(i*7 & 255 for i in range(width*height))
    rng = random.Random(0x454604)
    for op in (15, 16, 19):
        inputs, expected = [], bytearray()
        total = 0
        for i in range(frames):
            left, right = sorted(rng.sample(range(width), 2))
            top, bottom = sorted(rng.sample(range(height), 2))
            if i % 4 == 0:
                left, top, right, bottom = 0, 0, width-1, height-1
            elif i % 4 == 1:
                right, bottom = left, top
            clip = left, top, right, bottom
            vm.mem_write(CTX, words(LIST, address_frame, 0, TABLE, *clip))
            vm.mem_write(address_frame, frame)
            pointers = []
            count = 1 if i < frames//2 else 12
            inputs.append((*clip, count))
            for _ in range(count):
                shape = total % 13
                total += 1
                x = [rng.randrange(-20000, width*256+20480) for _ in range(3)]
                y = [rng.randrange(-16000, height*256+18800) for _ in range(3)]
                if i == 0:
                    x = [0, (width-1)*256, 0]
                    y = [0, 0, height*256]
                elif shape < 3:
                    y[shape] = y[(shape+1) % 3]
                elif shape == 3:
                    y = [rng.randrange(height*256)] * 3
                elif shape == 4:
                    x[0] = x[1] = x[2]
                elif shape in (5, 6, 7):
                    # Short edges straddling a row boundary, around the
                    # lookup slope's 64-unit cutoff.
                    y[0] = (top+1)*256-1
                    y[1] = y[0] + shape + 58
                    x[0], x[1] = 0, 65535
                elif shape == 8:
                    x = [left*256, right*256+255, left*256]
                    y = [top*256, top*256, bottom*256+255]
                elif shape == 9:
                    x[0], y[0] = x[1], y[1]
                elif shape == 10:
                    y = [-7500*256, 256, (7500 + i % 2)*256]
                color, shading = rng.getrandbits(32), rng.getrandbits(32)
                shades = [rng.randrange(65536) for _ in range(3)]
                inputs.append((op, x[0], y[0], color, shading, x[1], y[1], x[2], y[2], *shades))
                command = [op]
                for j in range(3):
                    command.extend((x[j], y[j]))
                    if op != 19:
                        command.append(0)
                    if op == 16:
                        command.append(shades[j])
                command.append(color)
                if op != 16:
                    command.append(SHADE if op == 19 else shading)
                address = COMMANDS + 64*len(pointers)
                vm.mem_write(address, words(*command))
                pointers.append(address)
            vm.mem_write(LIST, words(*pointers, 0))
            vm.reg_write(UC_X86_REG_ESI, CTX)
            run(vm, 0x44f0e9)
            expected.extend(vm.mem_read(address_frame, len(frame)))
        compare(inputs, expected, width, height)
        print(f'Matched {total} opcode {op} triangles across {frames} Windows frames at {width}x{height}.')


def dispatch():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    # Stop each Windows draw at its handler, keeping the real list traversal.
    handlers = ((0x454548,), (0x450630, 0x453790), (0x451747, 0x4549a3, 0x44f1fb),
                (0x450693, 0x452ecb, 0x454604), (0x455648, 0x452800, 0x44ff60, 0x452050),
                (0x4516f0,))
    calls = []

    def record(cpu, pc, size, group):
        calls.append(group)

    jumps = struct.unpack('<23I', vm.mem_read(0x4abe10, 23 * 4))
    for group, targets in enumerate(handlers):
        for target in targets:
            # Direct jump handlers rejoin the loop. Call wrappers return normally.
            stub = b'\xe9' + struct.pack('<i', 0x44f17d - target - 5) if target in jumps else b'\xc3'
            vm.mem_write(target, stub)
            vm.hook_add(UC_HOOK_CODE, record, group, begin=target, end=target)
    rng = random.Random(0x438030)
    valid = [0, 1, 2, 7, 11, 12, 13, *range(15, 23)]
    rows = [[], valid] + [[op] for op in range(len(jumps))]
    for i in range(128):
        row = rng.choices(valid, k=i)
        if i % 2:
            row.insert(i // 2, 6)
        rows.append(row)
    data = ''.join(' '.join(map(str, [len(row), *row]))+'\n' for row in rows)
    output = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--dispatch'], input=data, text=True)
    for row, line in zip(rows, output.splitlines(), strict=True):
        calls.clear()
        vm.mem_write(LIST, words(*(COMMANDS + 4 * i for i in range(len(row))), 0))
        if row:
            vm.mem_write(COMMANDS, words(*row))
        run(vm, 0x438030, CTX)
        result, = struct.unpack('<i', words(vm.reg_read(UC_X86_REG_EAX)))
        assert [*calls, result] == list(map(int, line.split())), (row, calls, result, line)
    print(f'Matched {len(rows)} Windows command lists, handler groups and return codes.')


def immediate():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    frame, players, context = 0x563db0, 0x960000, 0x498730
    vm.mem_write(TABLE, bytes((17 + (i >> 8)*37 + i*13) & 255 for i in range(65536)))
    vm.mem_write(0x63c5bc, words(LIST))
    vm.mem_write(0x63c600, words(COMMANDS))
    vm.mem_write(0x552ffc, words(players))
    rng = random.Random(0x43e6d0)
    for width, height in ((320, 200), (640, 480), (800, 600)):
        vm.mem_write(0x553000, words(width))
        run(vm, 0x43e6a0, width, height, 0)
        pixels = bytes(i * 7 & 255 for i in range(width * height))
        rows = []
        for i in range(16):
            l, t = rng.randrange(width//2), rng.randrange(height//2)
            r, b = rng.randrange(l+15, width), rng.randrange(t, height)
            if i == 0:
                l, t, r, b = 0, 0, width-1, height-1
            if i == 1:
                r, b = l+16, t
            for op in (0, 1, 11, -1):
                x, y = rng.randint(l, r), rng.randint(t, b)
                x2, y2 = rng.randrange(-width, 2 * width), rng.randrange(-height, 2 * height)
                if i % 3 == 0:
                    x, y = l-1, b+1
                if i == 1:
                    x2, y2 = x, y
                rows.append((op, width, height, l, t, r, b, x, y, x2, y2, rng.getrandbits(32), rng.getrandbits(32)))
        data = ''.join(' '.join(map(str, row))+'\n' for row in rows)
        actual = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--immediate'], input=data.encode())
        offset = 0
        for n, row in enumerate(rows):
            op, _, _, l, t, r, b, x, y, x2, y2, color, shade = row
            vm.mem_write(frame, pixels)
            if op == -1:
                player = n // 4 % 2
                vm.mem_write(players + player * 76 + 44, words(l, t, r+1, b+1))
                run(vm, 0x438180, player)
            else:
                vm.mem_write(context, words(LIST, frame, frame, TABLE, l, t, r, b))
                vm.mem_write(COMMANDS, b'\xab' * 32 + words(shade) + b'\xab' * 4)
                vm.mem_write(LIST, b'\xcd' * 8)
                if op == 0:
                    run(vm, 0x43e6d0)
                elif op == 1:
                    run(vm, 0x445eb0, x, y, color)
                else:
                    run(vm, 0x445e20, x, y, x2, y2, color)
                assert vm.mem_read(LIST, 8) == words(COMMANDS, 0)
                assert actual[offset:offset+40] == vm.mem_read(COMMANDS, 40), row
                assert actual[offset+40:offset+56] == vm.mem_read(4835884, 16), row
                offset += 56
            assert actual[offset:offset+len(pixels)] == vm.mem_read(frame, len(pixels)), row
            offset += len(pixels)
        assert offset == len(actual)
        print(f'Matched {len(rows)} Windows resets, points, lines and viewport flips at {width}x{height}.')


def clears():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vm.mem_write(TABLE, bytes(((i >> 8)*37 + i*13) & 255 for i in range(65536)))
    vm.mem_write(LIST, words(COMMANDS, 0))
    frame = bytes(i*7 & 255 for i in range(64000))
    rng = random.Random(0x44f070)
    inputs, expected = [], bytearray()
    for width in range(16, 321):
        left = rng.randrange(321-width)
        top = rng.randrange(200)
        clip = (left, top, left+width-1, rng.randrange(top, 200))
        color, shade = rng.getrandbits(32), rng.getrandbits(24)
        inputs.extend(((*clip, 1), (0, 0, 0, color, shade)))
        vm.mem_write(CTX, words(LIST, FRAME, 0, TABLE, *clip))
        vm.mem_write(COMMANDS, words(0, color, shade))
        vm.mem_write(FRAME, frame)
        vm.reg_write(UC_X86_REG_ESI, CTX)
        run(vm, 0x44f0e9)
        expected.extend(vm.mem_read(FRAME, 64000))
    compare(inputs, expected)
    print('Matched Windows clear commands for all 305 clip widths from 16 through 320.')


def lines():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vm.mem_write(TABLE, bytes(((i >> 8)*37 + i*13) & 255 for i in range(65536)))
    vm.mem_write(SHADE, bytes(((i >> 8)*31 + i*11) & 255 for i in range(65536)))
    frame = bytes(i*7 & 255 for i in range(64000))
    rng = random.Random(0x451747)
    inputs, expected = [], bytearray()
    total = 0
    for n in range(384):
        op = 11 + n % 3
        left, right = sorted(rng.sample(range(320), 2))
        top, bottom = sorted(rng.sample(range(200), 2))
        if n < 3:
            left, top, right, bottom = 0, 0, 319, 199
        elif n < 6:
            right, bottom = left, top
        vm.mem_write(CTX, words(LIST, FRAME, 0, TABLE, left, top, right, bottom))
        vm.mem_write(FRAME, frame)
        pointers = []
        x, y, r, b = left*256, top*256, right*256+255, bottom*256+255
        segments = [(x, y, x, y), (r, b, x, y), (x, b, r, y), (x-1, y, x-1, b),
                    (r, b+1, r, y-1), (x-1, b, r+1, b), (r+1, y, x-1, y)]
        for _ in range(16):
            xy = (rng.randrange(-81920, 163840), rng.randrange(-51200, 102400),
                  rng.randrange(-81920, 163840), rng.randrange(-51200, 102400))
            segments.extend((xy, xy[2:] + xy[:2]))
        inputs.append((left, top, right, bottom, len(segments)))
        for x0, y0, x1, y1 in segments:
            color, shade = rng.getrandbits(32), rng.getrandbits(32)
            start, end = rng.randrange(65536), rng.randrange(65536)
            inputs.append((op, x0, y0, color, shade, x1, y1, start, end))
            address = COMMANDS + len(pointers)*40
            pointers.append(address)
            tail = (color, shade) if op == 11 else (color if op == 12 else SHADE, start, end)
            vm.mem_write(address, words(op, x0, y0, 0, x1, y1, 0, *tail))
        vm.mem_write(LIST, words(*pointers, 0))
        vm.reg_write(UC_X86_REG_ESI, CTX)
        run(vm, 0x44f0e9)
        expected.extend(vm.mem_read(FRAME, 64000))
        total += len(pointers)
    compare(inputs, expected)
    print(f'Matched {total} Windows line commands across 384 clipped frames.')


def points():
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vm.mem_write(TABLE, bytes(((i >> 8)*37 + i*13) & 255 for i in range(65536)))
    vm.mem_write(SHADE, bytes(((i >> 8)*31 + i*11) & 255 for i in range(65536)))
    frame = bytes(i*7 & 255 for i in range(64000))
    rng = random.Random(0x450630)
    inputs, expected = [], bytearray()
    total = 0
    for n in range(128):
        left, right = sorted(rng.sample(range(320), 2))
        top, bottom = sorted(rng.sample(range(200), 2))
        if n < 2:
            left, top, right, bottom = 0, 0, 319, 199
        vm.mem_write(CTX, words(LIST, FRAME, 0, TABLE, left, top, right, bottom))
        vm.mem_write(FRAME, frame)
        pointers = []
        def edges(lo, hi):
            return [-2**31, lo*256-1, lo*256, lo*256+1, hi*256, hi*256+255, hi*256+256, 2**31-1]
        coords = [(x, y) for x in edges(left, right) for y in edges(top, bottom)]
        coords.extend((rng.randrange(left*256, right*256), rng.randrange(top*256, bottom*256))
                      for _ in range(64))
        inputs.append((left, top, right, bottom, len(coords)))
        for x, y in coords:
            op = 1+n%2
            color, shade = rng.getrandbits(32), rng.getrandbits(32)
            inputs.append((op, x, y, color, shade))
            address = COMMANDS + len(pointers)*24
            pointers.append(address)
            vm.mem_write(address, words(1, x, y, 0, color, shade) if op == 1
                         else words(2, x, y, color, SHADE | (shade & 65535)))
        vm.mem_write(LIST, words(*pointers, 0))
        vm.reg_write(UC_X86_REG_ESI, CTX)
        run(vm, 0x44f0e9)
        expected.extend(vm.mem_read(FRAME, 64000))
        total += len(pointers)
    compare(inputs, expected)
    print(f'Matched {total} Windows point commands across 128 clipped frames.')


def main():
    tables()
    emitters()
    scene()
    opaque()
    points()
    triangles(320, 200, 240)
    triangles(640, 480, 12)
    triangles(800, 600, 12)
    triangles(1400, 600, 12)
    dispatch()
    immediate()
    clears()
    lines()
    vm = machine(pefile.PE(data=load_target(ROOT)[1]))
    vm.mem_write(SHADE, bytes(((i >> 8)*37 + i*13) & 255 for i in range(65536)))
    vm.mem_write(TEXTURE, bytes(((i >> 8)*31 + i*11) & 255 for i in range(65536)))
    vm.mem_write(LIST, words(COMMANDS, 0))
    frame = bytes(i*7 & 255 for i in range(64000))
    rows = list(cases())
    data = subprocess.check_output([ROOT / 'port/build-san/rd_raster_tests', '--quads'],
                                   input=''.join(' '.join(map(str, row))+'\n' for row in rows).encode())

    def triangle(cpu, address, size, user):
        ptr, = struct.unpack('<I', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+4, 4))
        *xy, uv, texture, lookup = struct.unpack('<9I', cpu.mem_read(ptr+4, 36))
        assert (texture, lookup) == (TEXTURE, SHADE)
        coords = struct.unpack('<6I', cpu.mem_read(uv, 24))
        for j in (0, 2, 4):
            output.extend(words(*xy[j:j+2], *coords[j:j+2]))

    vm.hook_add(UC_HOOK_CODE, triangle, begin=0x44ff60, end=0x44ff60)
    offset = drawn = changed = 0
    for i, (draw, x, y, *params) in enumerate(rows):
        if not draw and i == drawn:
            vm.mem_write(0x44ff60, b'\xc3')
            vm.ctl_remove_cache(0x44ff60, 0x44ff61)
        output = bytearray()
        vm.mem_write(COMMANDS, words(7, COMMANDS+20, COMMANDS+52, x, y,
                                     *params[:6], TEXTURE, SHADE, *params[6:]))
        vm.mem_write(FRAME, frame)
        vm.reg_write(UC_X86_REG_ESI, CTX)
        run(vm, 0x44f0e9)
        assert len(output) == 96 and data[offset:offset+96] == output, (i, rows[i])
        offset += 96
        if draw:
            drawn += 1
            pixels = vm.mem_read(FRAME, 64000)
            changed += pixels != frame
            assert data[offset:offset+64000] == pixels, (i, rows[i])
            offset += 64000
    assert offset == len(data) and changed > 100
    print(f'Matched {2*len(rows)} Windows triangle calls and {drawn} transformed quad frames.')


if __name__ == '__main__':
    main()
