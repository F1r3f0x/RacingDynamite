"""Compare Windows queue insertion and flush with independent native link storage."""
from random import Random
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from replay_lisa import ROOT, UC_X86_REG_ESP, load_target, machine, pefile, run, words
from replay_primitives import BINARY

COPY, FREE, SPRITE, DISPATCH = 0x460cf0, 0x4611b0, 0x4612e0, 0x456d10
COUNT, CURSOR, BUCKETS, STATE = 0x51fe44, 0x51fe28, 0x51feac, 0x520390
STREAM, SENTINEL = 0x51fce0, 0x51fb60
MESH, POINTS, FACES, UV, IDS, PARAMS, SURFACE, LINKS = range(0x980000, 0x988000, 0x1000)


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    dispatched = []
    frame = 0x990000
    run(cpu, 0x456f60, frame, 64, 64, 64, 8)
    for address in (0x51a9d8, 0x51aa5c):
        cpu.mem_write(address, words(0xa00000, 0xa10000, 0xa20000))
    cpu.mem_write(0x50ebb8, words(0x457250))
    cpu.mem_map(0x90800000, 131072)
    cpu.mem_write(0x90800000, bytes((17*i + 31*(i>>8) + 43*(i>>16)) & 255 for i in range(131072)))

    def read(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    def service(cpu, pc, size, user):
        sp = cpu.reg_read(UC_X86_REG_ESP)
        dst, ident = read(sp+4), read(sp+8)
        if pc == COPY:
            cpu.mem_write(PARAMS, words(12, int(ident != 0), ident, 0))
            cpu.mem_write(dst, bytes(33) + words(PARAMS))
        elif pc == SPRITE:
            cpu.mem_write(dst, words(0, 64, 48, 0, 0x90807654 + ((ident & 1) << 16)))
        elif pc == DISPATCH:
            assert read(dst+4) == STREAM and read(read(dst)) == 0
            dispatched.append(True)

    for pc in (COPY, FREE, SPRITE, DISPATCH):
        if pc != DISPATCH:
            cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
    rng = Random(4590)
    expected, requests = bytearray(), bytearray()
    total = 0
    for case in range(300):
        cpu.mem_write(frame, bytes([9])*4096)
        run(cpu, 0x45f020)
        run(cpu, 0x45f390)
        assert read(STATE) == read(COUNT) == read(SENTINEL) == 0
        assert read(CURSOR) == 0x51fe90 and read(0x5203c8) == 0x51fcf8
        # The executable stores cursors and link words inside the bucket array.
        # Keep faces out of these slots. Three packets fit before stream overlap.
        reset = list(struct.unpack('<1024I', cpu.mem_read(BUCKETS, 4096)))
        for addr in (STATE, 0x5203c8):
            reset[(addr-BUCKETS)//4] = SENTINEL
        assert reset == [SENTINEL]*1024
        cpu.mem_write(CURSOR, words(SURFACE))
        n = min(case, 3)
        requests.extend(words(n))
        cpu.mem_write(MESH, words(3*n, 0, 0, n, FACES, UV, 0, IDS))
        for i in range(n):
            z = rng.choice([1, 128, 256, 21845, 21846, 100000, 0x3fffffff, -1, 0])
            if case < 30:
                z = 128
            corners = [(8+i, 80, z), (64, 24, z), (16, 16, z)]
            if case >= 30 and rng.randrange(4) == 0:
                corners.reverse()
            if case % 11 == 0:
                corners[1] = corners[0]
            pts = b''.join(struct.pack('<iii', x*192, y*192, depth) for x, y, depth in corners)
            uv = struct.pack('<6f', *(rng.uniform(-4, 4) for _ in range(6)))
            material = words(1 + i % 2 if case < 30 else rng.randrange(3))
            requests.extend(pts + uv + material)
            cpu.mem_write(POINTS+36*i, pts)
            cpu.mem_write(FACES+16*i, words(3, 3*i, 3*i+1, 3*i+2))
            cpu.mem_write(UV+24*i, uv)
            cpu.mem_write(IDS+4*i, material)
        run(cpu, 0x45f030, MESH, 0, 0, POINTS)
        count = read(STATE)
        assert count <= n and read(COUNT) == 4*count and read(CURSOR) == SURFACE+32*count
        # Relocate actual Windows links before traversing all 1024 heads.
        # Preserve next, packet indices and bucket selection from the executable.
        start = BUCKETS+17*4

        def relocate(ptr):
            if ptr == SENTINEL:
                return ptr
            assert start <= ptr < start+8*count and (ptr-start) % 8 == 0
            return LINKS + ptr-start

        for i in range(count):
            link = start + 8*i
            cpu.mem_write(LINKS+8*i, words(relocate(read(link)), read(link+4)))
        heads = list(struct.unpack('<1024I', cpu.mem_read(BUCKETS, 4096)))
        for addr in (STATE, 0x5203c8, *range(start, start+8*count, 4)):
            heads[(addr-BUCKETS)//4] = SENTINEL
        cpu.mem_write(BUCKETS, words(*map(relocate, heads)))
        dispatched.clear()
        run(cpu, 0x45f3e0)
        assert len(dispatched) == bool(count) and read(STREAM+16*count) == 0
        expected.extend(words(count))
        total += count
        for i in range(count):
            a, b, c, texture = struct.unpack('<4I', cpu.mem_read(STREAM+16*i, 16))
            for p in (a, b, c):
                expected.extend(cpu.mem_read(p, 12))
            assert read(texture+4) == 0
            expected.extend(cpu.mem_read(texture, 4) + cpu.mem_read(texture+8, 24))
        pixels = cpu.mem_read(frame, 4096)
        if case == 3:
            assert len(set(pixels)) > 100
        expected.extend(pixels)
    actual = subprocess.check_output([BINARY, '--queue'], input=requests)
    assert total > 100 and actual == expected, (total, len(actual), len(expected))
    print(f'Matched 300 Windows queue cycles and {total} sorted triangles including complete indexed frames.')


if __name__ == '__main__':
    main()
