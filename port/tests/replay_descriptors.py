"""Compare sprite descriptors and their owners through installed Windows callbacks."""
import struct
import subprocess

from replay_packing import BINARY, DESC, SOURCE, INIT, machine

IMAGES, NAME, BORROWED, OWNED = 0x520380, DESC + 128, DESC + 256, DESC + 512
IMAGE, CREATE, FREE, COPY = 0x456dc0, 0x456de0, 0x456e00, 0x456e10


def cases():
    for index in range(144):
        width, height = [(1, 1), (17, 3), (8, 13), (65, 29), (256, 1), (1, 256)][index % 6]
        # Both named and unnamed records, valid IDs, holes and out-of-range IDs.
        requested = (1, 0, 1, -7, 1, 2, 1, 999, 1, 1000, 1, 0x7fffffff)[index // 12]
        yield width, height, width + index % 7, index, requested


def main():
    cpu, run, read, allocated = machine()
    cpu.mem_write(IMAGES, bytes(16))
    run(INIT)
    run(0x4611d0)
    run(0x456e60)
    workspaces = allocated.copy()
    assert len(workspaces) == 6
    assert read(0x50ebd4, 4) == (0x45c920, 0x461360, 0x45c940, 0x45c960)

    def emit(address, owned=False):
        w = list(read(address, 16))
        name = bytes(cpu.mem_read(w[0], 32)).split(b'\0', 1)[0].decode() if w[0] else '-'
        checksum = 0
        for y in range(w[2]):
            for byte in cpu.mem_read(w[4] + y*w[5], w[1]):
                checksum = (checksum * 31 + byte) & 0xffffffff
        if owned:
            w[6], w[7] = int(w[6] == w[0]), int(w[7] == w[4])
            w[4] = int(bool(w[4]))
        else:
            w[4] &= 65535
        return [name, *w[1:], checksum]

    records = ''.join('%d %d %d %d %d\n' % case for case in cases())
    rows = subprocess.check_output([BINARY.with_name('rd_phase5_tests'), '--descriptors'],
                                   input=records, text=True).splitlines()
    for case, row in zip(cases(), rows, strict=True):
        width, height, pitch, seed, requested = case
        arg = requested & 0xffffffff
        cpu.mem_write(NAME, f'sprite_{seed}\0'.encode())
        cpu.mem_write(SOURCE, bytes((i*39 + seed) & 255 for i in range(pitch * height)))
        cpu.mem_write(DESC, struct.pack('<16I', NAME if seed % 3 else 0, width, height, seed,
                                       SOURCE, pitch, *(0xf0000000 + 16*seed + i for i in range(6, 16))))
        image = run(IMAGE, DESC, 0)
        assert image == 1
        cpu.mem_write(NAME, b'X')
        cpu.mem_write(SOURCE, bytes(pitch * height))
        table, = read(IMAGES + 12)
        record, = read(table + 4 * image)
        expected = [image, *emit(record)]
        direct = run(0x4612e0, BORROWED, arg)
        expected += [direct - 2**32 if direct >= 2**31 else direct, *emit(BORROWED)]
        expected += [run(COPY, BORROWED, arg), *emit(BORROWED)]
        expected.append(run(CREATE, OWNED, arg))
        if requested == image:
            for slot in (0, 4):
                original, = read(record + 4 * slot)
                assert read(BORROWED + 4 * slot)[0] == original
                if original:
                    assert read(OWNED + 4 * slot)[0] != original
        expected += [run(IMAGE, 0, image), *emit(OWNED, True)]
        cpu.mem_write(OWNED, struct.pack('<I', NAME))
        cpu.mem_write(OWNED + 16, struct.pack('<I', SOURCE))
        expected.append(run(FREE, OWNED))
        assert allocated == workspaces | {table}
        assert row.split() == list(map(str, expected)), (case, row, expected)
    print(f'Matched {len(rows)} Windows sprite descriptor lifetimes across direct and dispatched calls.')


if __name__ == '__main__':
    main()
