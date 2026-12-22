"""Compare scene RNG consumption, signed-byte samples and depth chains with Windows."""
import random
import struct
import subprocess

from replay_lisa import ROOT, init_scene, run, words

BINARY = ROOT / 'port/build-san/rd_phase5b_tests'


def read(cpu, address):
    return struct.unpack('<I', cpu.mem_read(address, 4))[0]


def scenes():
    seeds = [0, 1, 0x80000000, 0xffffffff] + [n * 100003 for n in range(1, 17)]
    data = ''.join(f'{seed}\n' for seed in seeds)
    result = subprocess.check_output([BINARY, '--scene-tail'], input=data, text=True).splitlines()
    assert len(result) == len(seeds) * 210
    cpu, camera = init_scene()
    cpu.mem_write(camera + 0x38, bytes(36))
    cpu.mem_write(0x498730 + 16, words(-1, 2, 318, 197))
    for j, seed in enumerate(seeds):
        cpu.mem_write(0x4bb08c, words(seed))
        cpu.mem_write(0x49c9bc, words(1))
        cpu.mem_write(0x50dd4c, words(0))
        cpu.mem_write(0x63c5b0, words(6))
        for i in range(210):
            if i == 105:
                # Register two zero-filled 256 x 256 planes after the three
                # original regions. Compare the restart and shutdown again.
                cpu.mem_write(0x63b610 + 24, words(0x1510000, 65536, 0x1520000, 65536))
                cpu.mem_write(0x63c5b0, words(10))
                cpu.mem_write(0x49c9bc, words(1))
            run(cpu, 0x4466d0)
            expected = [read(cpu, a) for a in (0x4bb08c, 0x49c9bc, 0x50dd4c)]
            expected.extend(struct.unpack('<4i', cpu.mem_read(0x49ca2c, 16)))
            actual = list(map(int, result[j * 210 + i].split()))
            assert expected == actual, (seed, i, expected, actual)
    print(f'{len(result)} Windows scene seeds, counters, checksums and clip bounds matched')


def buckets():
    rng = random.Random(317)
    cases = [[], [0], [5999], [0, 5999] * 7000, list(range(6000))]
    cases += [[rng.randrange(limit) for _ in range(n)]
              for limit in (1, 5, 6000) for n in (3, 99, 1287, 14000)]
    data = ''.join(' '.join(map(str, [len(row), *row])) + '\n' for row in cases)
    lines = subprocess.check_output([BINARY, '--buckets'], input=data, text=True).splitlines()
    cpu, _ = init_scene()
    heads, output, nodes = read(cpu, 0x63b5e8), read(cpu, 0x63c5bc), 0x1510000
    for row, line in zip(cases, lines, strict=True):
        table = [0] * 6000
        packets = bytearray()
        for i, depth in enumerate(row):
            packets.extend(words(i + 1, table[depth]))
            table[depth] = nodes + 8 * i
        cpu.mem_write(heads, words(*table))
        if packets:
            cpu.mem_write(nodes, bytes(packets))
        run(cpu, 0x44b570)
        assert cpu.mem_read(heads, 24000) == bytes(24000)
        actual = list(map(int, line.split()))
        assert len(actual) == len(row)
        assert cpu.mem_read(output, 4 * (len(row) + 1)) == words(*(v + 1 for v in actual), 0)
    print(f'{len(cases)} depth chains matched Windows across {sum(map(len, cases))} commands')


def stops():
    cpu, camera = init_scene()
    rows = [(op, n) for op in range(24) if read(cpu, 0x49c8e0 + op * 4) == 0x44b560
            for n in (0, 1, 7, 13)]
    assert len(rows) == 32
    data = ''.join(f'{op} {n}\n' for op, n in rows)
    lines = subprocess.check_output([BINARY, '--stops'], text=True, input=data).splitlines()
    mesh, vertex, obj = 0x1510000, 0x1520000, 0x1530000
    cpu.mem_write(read(cpu, 0x63c5cc), words(obj, obj + 48))
    cpu.mem_write(read(cpu, 0x63c5fc), words(mesh, vertex, mesh + 256, vertex))
    cpu.mem_write(vertex, words(257, 257, 3000))
    cpu.mem_write(mesh + 256, words(1, 1, 0, 0, 0, 1, 0, 101))
    cpu.mem_write(camera + 0x60, words(2))
    for (op, n), line in zip(rows, lines, strict=True):
        points = b''.join(words(1, 0, i + 1) for i in range(n))
        cpu.mem_write(mesh, words(1, n + 2, 0, 0, 0) + points + words(op, 1, 0, n + 2))
        # Stop only this submesh, then flatten in a separate render pass.
        cpu.mem_write(camera + 0x38, words(0, 0, 0, 0, 0, 0, 1, 0, 0))
        run(cpu, 0x4466d0)
        count = read(cpu, camera + 0x68)
        assert count == n + 1 and read(cpu, 0x50dd6c) == 0
        cpu.mem_write(camera + 0x50, words(0, 1))
        run(cpu, 0x4466d0)
        output = read(cpu, 0x63c5bc)
        payload = [read(cpu, read(cpu, output + i * 4) + 16) for i in range(count)]
        assert [count, *payload] == list(map(int, line.split())), (op, n, payload, line)
    print(f'{len(rows)} Windows submesh stops and deferred draws matched')


if __name__ == '__main__':
    scenes()
    buckets()
    stops()
