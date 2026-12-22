"""Compare surface banks and display operations with the installed Windows callbacks."""
import io
import itertools
import random
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP
from replay_packing import machine
from replay_sprites import native, words

PRIMARY, BACK, OFFSCREEN = 0x50e778, 0x50e688, 0x50e7a8
RECORDS = (PRIMARY, *(BACK + i * 48 for i in range(5)), *(OFFSCREEN + i * 48 for i in range(20)))
OBJECT, TABLE, CODE, RGB = 0x920000, 0x920200, 0x921000, 0x930000
ENTRIES = 0x512450


def cases():
    rng = random.Random(0x456a40)
    for seed, flags in enumerate(itertools.product(range(3), range(2), range(2), range(2), range(2), range(2))):
        for _ in range(4):
            w, h = rng.randint(1, 17), rng.randint(1, 11)
            x, y = rng.randrange(18 - w), rng.randrange(12 - h)
            dx, dy = rng.randrange(18 - w), rng.randrange(12 - h)
            active, lost = rng.getrandbits(26), rng.getrandbits(26)
            yield active, lost, seed, *flags, x, y, w, h, dx, dy
    for i in range(26):
        yield 1 << i, 1 << i, i, 1, 1, 1, 1, 1, 0, 0, 0, 17, 11, 0, 0


def main():
    cpu, run, read, _ = machine()
    for slot, entry in [(0x50eb7c, 0x45c160), (0x50eb88, 0x45c4b0),
                        (0x50eb98, 0x45c6d0), (0x50eb9c, 0x45c730)]:
        cpu.mem_write(slot, words(entry))
    for i, record in enumerate(RECORDS):
        cpu.mem_write(OBJECT + 4*i, words(TABLE))
        cpu.mem_write(record, bytes([0xaa]) * 48)

    def driver(vm, address, size, data):
        nonlocal lost, flips
        sp = vm.reg_read(UC_X86_REG_ESP)
        obj, = read(sp + 4)
        idx = (obj - OBJECT) // 4
        result = 0
        if address == CODE + 0x60:  # IsLost
            result = 0x887601c2 if lost & (1 << idx) else 0
        elif address == CODE + 0x6c:
            lost &= ~(1 << idx)
        elif address == CODE + 0x38:  # GetCaps
            vm.mem_write(read(sp + 8)[0], words(0x10 if flip else 0))
        elif address == CODE + 0x2c:
            assert idx == 0 and read(sp + 8, 2) == (OBJECT + 4, 0)
            flips += 1
        elif address == CODE + 0x18:
            assert read(sp + 8, 4) == (0, 0, 256, ENTRIES)
        else:
            # A resident BltFast copies from a snapshot for overlapping rectangles.
            tx, ty, source, rect, flags = read(sp + 8, 5)
            assert idx == 1 and flags == 0x10
            assert source == OBJECT + (4 if same else 24)
            left, top, right, bottom = read(rect, 4)
            assert (left, top, right, bottom, tx, ty) == (x, y, x+w, y+h, dx, dy)
            for r in range(bottom - top):
                start = (top + r)*17 + left
                out = (ty + r)*17 + tx
                pixels[out:out+w] = image[start:start+w]
        vm.reg_write(UC_X86_REG_EAX, result)

    for slot, argc in [(0x60, 1), (0x6c, 1), (0x38, 2), (0x2c, 3), (0x18, 5), (0x1c, 6)]:
        address = CODE + slot
        cpu.mem_write(TABLE + slot, words(address))
        cpu.mem_write(address, b'\xc2' + struct.pack('<H', argc * 4))
        cpu.hook_add(UC_HOOK_CODE, driver, begin=address, end=address)

    rows = list(cases())
    stream = io.BytesIO(native('--surface-banks', rows))
    assert stream.read(4) == words(run(0x456a40))
    for record in RECORDS:
        assert stream.read(48) == cpu.mem_read(record, 48)
    for case in rows:
        active, lost, seed, kind, flip, palette, src, dst, same, x, y, w, h, dx, dy = case
        for i, record in enumerate(RECORDS):
            cpu.mem_write(record, words((active >> i) & 1, 0))
            cpu.mem_write(record + 44, words(OBJECT + 4*i))
        assert stream.read(8) == words(run(0x456c50), run(0x456c50)), case
        assert stream.read(104) == words(*(read(record + 4)[0] for record in RECORDS)), case
        cpu.mem_write(RGB, bytes((seed + 37*i) & 255 for i in range(768)))
        cpu.mem_write(0x512448, words(OBJECT if palette else 0))
        cpu.mem_write(ENTRIES, bytes(1024))
        assert stream.read(4) == words(run(0x456c40, RGB)), case
        entries = cpu.mem_read(ENTRIES, 1024)
        assert stream.read(768) == bytes(b for i, b in enumerate(entries) if i % 4 != 3), case
        cpu.mem_write(BACK, words(dst))
        cpu.mem_write(BACK + 40, words(kind))
        cpu.mem_write(OFFSCREEN, words(src))
        image = bytes((seed + 13*i) & 255 for i in range(187))
        pixels = bytearray(image if same else bytes(187))
        result = run(0x456b30, BACK if same else OFFSCREEN, x, y, w, h, BACK, dx, dy)
        assert stream.read(4) == words(result) and stream.read(187) == pixels, case
        flips = 0
        assert stream.read(8) == words(run(0x456c90, BACK), flips), case
    assert not stream.read()
    print('Matched 26 Windows bank records and', len(rows), 'restore, palette, blit and flip cases')


if __name__ == '__main__':
    main()
