"""Compare the live Windows sprite packing tree, bucket order and copied pixels."""
import random
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from replay_driving import ROOT, BINARY, pefile, load_target
from replay_road import STACK, STOP

INIT, ASSIGN, RELEASE = 0x4614d0, 0x461530, 0x4618b0
MALLOC, FREE = 0x469400, 0x4693b0
HEAD, BUCKETS, TEMPLATE = 0x51fe40, 0x51ff58, 0x51fc00
DESC, SOURCE, HEAP = 0x920000, 0x930000, 0x1000000


def operations():
    rng = random.Random(0x461530)
    # Fill a row exactly, release the middle and head, and reuse both gaps.
    for slot, width in enumerate((64, 80, 112, 1)):
        yield slot, width, 17
    for slot in (1, 0, 2):
        yield slot, 0, 0
        yield slot, (64, 80, 112)[slot], 17
    for slot in range(4):
        yield slot, 0, 0
    for slot, extent in enumerate(((256, 256), (1, 256), (255, 256), (256, 1), (1, 1))):
        yield slot, *extent
    for slot in (2, 3, 0, 1, 4):
        yield slot, 0, 0
    for _ in range(420):
        slot = rng.randrange(64)
        if rng.randrange(4):
            yield slot, rng.randint(1, 128), rng.choice((1, 8, 15, 16, 22, 32, 76, 129))
        else:
            yield slot, 0, 0
    for slot in rng.sample(range(64), 64):
        yield slot, 0, 0


def handles(cpu, run, read, allocations):
    # Exercise image allocation, growth and packing through the real handle
    # operation. No image services are stubbed.
    records, stack, cursor, images = 0x514bd8, 0x512c58, 0x51a998, 0x520380
    cpu.mem_write(images, bytes(16))
    run(0x4611d0)
    run(0x456e60)  # Install the Windows sprite callbacks and initialize the pool.
    assert read(0x50ebc0)[0] == 0x45c830
    workspaces = allocations.copy()
    assert len(workspaces) == 6
    assert cpu.reg_read(UC_X86_REG_EAX) == 1
    assert read(stack, 2000) == tuple(range(records, records + 24000, 12))
    assert not any(read(records, 6000)[::3])
    rng = random.Random(0x45c830)
    order = rng.sample(range(1, 2001), 2000)
    actions = [(0, 0), (1, 1)] + [(0, 1)] * 2001
    actions += [(i, 17) for i in order[:50]]
    actions += [(i, 0) for i in order[:100]] + [(order[0], 0), (order[1], 2)]
    actions += [(0, 5)] * 100 + [(i, 0) for i in reversed(order)]
    cases = [(slot, w, (i % 9 + 1 if w else 0), -i * 137, i * 613, i)
             for i, (slot, w) in enumerate(actions)]
    rows = subprocess.check_output([BINARY.with_name('rd_phase5_tests'), '--handles'],
                                   input=''.join('%d %d %d %d %d %d\n' % case for case in cases),
                                   text=True).splitlines()
    for case, row in zip(cases, rows, strict=True):
        slot, w, h, x, y, seed = case
        address = records + 12 * (slot - 1) if slot else 0
        cpu.mem_write(DESC, struct.pack('<6Iii', DESC + 128, w, h, seed, SOURCE, w, x, y))
        cpu.mem_write(DESC + 128, b'discard\0')
        cpu.mem_write(SOURCE, bytes([seed & 255]) * (w*h))
        run(0x456d40, DESC if w else 0, address)
        returned = cpu.reg_read(UC_X86_REG_EAX)
        pages = 0
        page, = read(HEAD)
        while page:
            pages += 1
            page, = read(page + 20)
        expected = [(returned - records)//12 + 1 if returned else 0,
                    (read(cursor)[0] - stack)//4, read(images)[0], pages]
        if returned or address:
            image, ox, oy = struct.unpack('<Iii', cpu.mem_read(returned or address, 12))
            expected.extend((image, ox, oy))
            if image:
                entry, = read(read(images + 12)[0] + 4 * image)
                name, width, height, flags, pixels, stride = read(entry, 6)
                assert not name and stride == 256
                expected.extend((width, height, flags, pixels & 65535, cpu.mem_read(pixels, 1)[0]))
        assert list(map(int, row.split())) == expected, (case, row, expected)
    assert not read(HEAD)[0] and read(cursor)[0] == stack + 8000
    assert allocations == workspaces | {read(images + 12)[0]}
    print(f'Matched {len(rows)} Windows handle operations across all 2,000 slots.')


def machine():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x60000)
    cpu.mem_map(HEAP, 0x2000000)
    cursor = HEAP
    allocations = set()

    def read(address, count=1):
        return struct.unpack(f'<{count}I', cpu.mem_read(address, count * 4))

    def service(vm, address, size, data):
        nonlocal cursor
        arg, = read(vm.reg_read(UC_X86_REG_ESP) + 4)
        if address == MALLOC:
            allocations.add(cursor)
            vm.reg_write(UC_X86_REG_EAX, cursor)
            cursor += (arg + 15) & ~15
            assert cursor < HEAP + 0x2000000
        elif arg:
            allocations.remove(arg)

    for address in (MALLOC, FREE):
        cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=address, end=address)

    def run(address, *args):
        cpu.mem_write(STACK, struct.pack(f'<{len(args)+1}I', STOP, *(arg & 0xffffffff for arg in args)))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(address, STOP, count=2000000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        return cpu.reg_read(UC_X86_REG_EAX)

    return cpu, run, read, allocations


def main():
    cpu, run, read, allocations = machine()

    def nodes(first):
        previous = 0
        while first:
            start, end, pixels, children, prior, following = read(first, 6)
            assert prior == previous
            yield start, end, pixels, children
            previous, first = first, following

    def snapshot():
        pages, parts = {}, []
        for _, _, base, children in nodes(read(HEAD)[0]):
            assert base & 65535 == 0
            pages[base] = len(pages)
            parts.append('P')
            for top, bottom, strip, leaves in nodes(children):
                assert strip == base + top * 256
                parts.append(f'S{top},{bottom}')
                for left, right, leaf, _ in nodes(leaves):
                    assert leaf == strip + left
                    parts.append(f'L{left},{right}')

        def location(ptr):
            return pages[ptr & ~65535] * 65536 + (ptr & 65535)

        for height, bucket in enumerate(read(BUCKETS, 257)):
            while bucket:
                bucket, node = read(bucket, 2)
                parts.append(f'B{height},{location(read(node + 8)[0])}')
        for slot in sorted(active):
            parts.append(f'I{location(active[slot])}')
        return ''.join(parts)

    for address, size in ((HEAD, 4), (TEMPLATE, 24), (BUCKETS, 257 * 4)):
        cpu.mem_write(address, b'\xaa' * size)
    run(INIT)
    assert not cpu.reg_read(UC_X86_REG_EAX) and not any(cpu.mem_read(TEMPLATE, 24))
    active = {}
    assert not snapshot()
    for invalid in (-1, 0, 257):
        for width, height in ((invalid, 2), (3, invalid)):
            original = struct.pack('<6i', 0, width, height, 0, 1, 19)
            cpu.mem_write(DESC, original)
            run(ASSIGN, DESC)
            run(RELEASE, DESC)
            assert cpu.mem_read(DESC, 24) == original and not snapshot()
    cases = [(slot, w, h, (w + i % 17) * (-1 if i % 5 == 0 else 1), i)
             for i, (slot, w, h) in enumerate(operations())]
    records = ''.join('%d %d %d %d %d\n' % case for case in cases)
    rows = subprocess.check_output([BINARY.with_name('rd_phase5_tests'), '--packing'],
                                   input=records, text=True).splitlines()
    total = 0
    for case, row in zip(cases, rows, strict=True):
        slot, w, h, pitch, seed = case
        descriptor = DESC + slot * 64
        if slot in active:
            run(RELEASE, descriptor)
            del active[slot]
        if w:
            source = bytes((37 * i + (i >> 8) + seed) & 255 for i in range(abs(pitch) * h))
            cpu.mem_write(SOURCE, source)
            start = SOURCE + max(0, (1 - h) * pitch)
            cpu.mem_write(descriptor, struct.pack('<5Ii', 0, w, h, 0, start, pitch))
            run(ASSIGN, descriptor)
            pixels, stride = read(descriptor + 16, 2)
            assert stride == 256
            active[slot] = pixels
            for y in range(h):
                assert cpu.mem_read(pixels + y*stride, w) == cpu.mem_read(start + y*pitch, w)
            total += w*h
        expected = snapshot()
        assert row == expected, (case, row[:180], expected[:180])
    assert not active and not allocations and not snapshot()
    print(f'Matched {len(cases)} Windows atlas states and {total} pixel bytes, all allocations released.')
    handles(cpu, run, read, allocations)


if __name__ == '__main__':
    main()
