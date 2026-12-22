"""Compare Lisa grid operations and all packed object fields with IGN_WIN."""
import random
import struct
import subprocess

from replay_lisa import ROOT, UC_X86_REG_EAX, init_scene, run, words

ENTRY = (0x446ca0, 0x446d90, 0x447070, 0x446eb0, 0x446f30, 0x447150, 0x4471c0)
DESC, MESH = 0x1510000, 0x1520001


def cases():
    rng = random.Random(915)
    edges = [-2**31, -65537, -1, 0, 1, 65535, 2**31 - 1]
    for cycle in range(256):
        width, height = [(512, 513), (513, 512), (2000, 2000), (768, 769)][cycle % 4]
        yield (0, width, height)

        def step(op, index, x=0, z=0):
            args = [op, index, x, rng.choice(edges), z, *rng.choices(edges, k=3)]
            if op in (1, 2):
                radius = rng.choice([0, 1, 65534]) if cycle % 5 == 0 else 65535
                n = rng.randrange(21)
                coords = rng.choices(edges, k=n * 3) if cycle % 2 else [
                    rng.randint(-100000, 100000) for _ in range(n * 3)]
                args += [rng.randrange(9), rng.randrange(65536), rng.randrange(65536),
                         radius, rng.randrange(65536), n, *coords]
            return args

        for i in range(5):  # fifth allocation must leave the pool unchanged
            yield step(1, i)
        for i in range(4):
            yield step(3, i, -i, 0)  # signed division rounds toward zero
        yield step(3, 1, 300, 300)
        yield step(5, 2, 300, 300)  # unlink with the stored pose
        yield step(5, 2)
        yield step(2, 1)
        yield step(4, 0, -1)
        yield step(4, 0, width + 1)
        yield step(4, 0, 0, height + 1)
        yield step(4, 0, width)
        yield step(4, 1, 0, 256)
        yield step(4, 0, 0, 256)
        yield step(5, 0)
        yield step(5, 3)
        yield step(4, 3, width, height)  # detached, no cell access
        yield step(6, 2)
        yield step(6, 0)
        yield step(1, 4)
        yield step(1, 2)
        yield step(2, 4)
        yield step(3, 4, 0, 256)
        yield step(3, 2, 255, 256)
        yield step(5, 1)


def capacity():
    grids = [(1, 1, 0), (256, 256, 1), (257, 257, 7), (2000, 2000, 11), (51200, 51200, 1500)]
    data = ''.join(f'{w} {h} {n}\n' for w, h, n in grids)
    output = subprocess.check_output([ROOT / 'port/build-san/rd_phase5b_tests', '--capacity'],
                                     text=True, input=data).splitlines()
    cpu, _ = init_scene()
    for grid, line in zip(grids, output, strict=True):
        run(cpu, ENTRY[0], *grid)
        assert cpu.reg_read(UC_X86_REG_EAX) == 0
        objects, = struct.unpack('<I', cpu.mem_read(0x63c5dc, 4))
        expected = []
        for i in range(grid[2] + 1):
            cpu.mem_write(DESC, bytes(32))
            run(cpu, ENTRY[1], DESC, MESH, 0, 0, 0, 0, 0)
            ptr, = struct.unpack('<I', cpu.mem_read(DESC, 4))
            assert cpu.reg_read(UC_X86_REG_EAX) == (0 if i < grid[2] else 0xffffffff)
            expected.append((ptr - objects) // 42 if ptr else -1)
        assert list(map(int, line.split())) == expected
    print('Windows allocation order and exhaustion matched for five pools including menu and race')


def main():
    cpu, _ = init_scene()

    def word(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    def handle(ptr):
        if not ptr:
            return -1
        assert objects <= ptr < objects + 4 * 42 and (ptr - objects) % 42 == 0
        return (ptr - objects) // 42

    rows = list(cases())
    data = ''.join(' '.join(map(str, row)) + '\n' for row in rows)
    output = subprocess.check_output([ROOT / 'port/build-san/rd_phase5b_tests', '--grid'],
                                     text=True, input=data).splitlines()
    lines = iter(output)
    for j, (op, index, *args) in enumerate(rows):
        if not op:
            width, height = index, args[0]
            run(cpu, ENTRY[0], width, height, 4)
            assert cpu.reg_read(UC_X86_REG_EAX) == 0
            objects, cells = word(0x63c5dc), word(0x63b5ec)
            count = word(0x63c5b8) * ((height + 255) // 256)
            cpu.mem_write(DESC, bytes(32 * 5))
            continue
        addr = DESC + index * 32
        cpu.mem_write(addr + 4, words(*args[:6]))
        params = [addr]
        if op in (1, 2):
            mesh = MESH + index * 256
            cpu.mem_write(mesh, words(args[11], 0, *args[12:]))
            params += [mesh, *args[6:11]]
        run(cpu, ENTRY[op], *params)
        expected = [int(cpu.reg_read(UC_X86_REG_EAX) == 0), handle(word(addr)), word(addr + 28)]
        for i in range(4):
            obj = objects + i * 42
            expected.append(handle(word(obj)))
            if word(obj):
                expected.append((word(obj + 4) - MESH) // 256)
                expected.extend(struct.unpack('<I3i7H', cpu.mem_read(obj + 8, 30)))
                expected.append(handle(word(obj + 38)))
        # A vertical camera over cell (3,3) covers all four fixture grids.
        for i in range(count):
            ptr = word(cells + i * 4)
            while ptr:
                expected.append(handle(ptr))
                ptr = word(ptr + 38)
        actual = list(map(int, next(lines).split()))
        assert expected == actual, (j, op, index, expected, actual)
    assert next(lines, None) is None
    print(f'{len(output)} Windows object operations matched in {len(rows) - len(output)} grids')


if __name__ == '__main__':
    capacity()
    main()
