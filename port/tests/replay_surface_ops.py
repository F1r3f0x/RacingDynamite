"""Replay the retail surface dispatchers against a resident DirectDraw surface."""
import io
import itertools
import struct

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP
from replay_packing import machine
from replay_sprites import native, words

RECORD, OBJECT, TABLE = 0x920000, 0x920100, 0x920200
PIXELS, INPUT = 0x930000, 0x940000


def cases():
    for active, prior, op in itertools.product(range(2), range(4), range(-1, 8)):
        yield active, prior, op, 17, 20, 1, 2, 11
    for prior, pitch, stride, sx, dx, width in itertools.product(
            range(4), (327, 328), (331, 332), (0, 1), range(4), (4, 7, 12, 159, 160, 161, 320)):
        yield 1, prior, 6, pitch, stride, sx, dx, width


def main():
    cpu, run, read, _ = machine()
    for slot, entry in [(0x50eb68, 0x45b730), (0x50eb78, 0x45c150), (0x50eb80, 0x45c1d0),
                        (0x50eb84, 0x45c3d0), (0x50eb90, 0x45c530), (0x50eb94, 0x45c680)]:
        cpu.mem_write(slot, words(entry))
    cpu.mem_write(OBJECT, words(TABLE))
    cpu.mem_write(INPUT, bytes((19*i + (i >> 8)) & 255 for i in range(336 * 10)))

    def driver(vm, address, size, data):
        if address == 0x921064:
            desc, = read(vm.reg_read(UC_X86_REG_ESP) + 12)
            vm.mem_write(desc + 16, words(pitch))
            vm.mem_write(desc + 36, words(PIXELS))
        vm.reg_write(UC_X86_REG_EAX, 0)

    for slot, argc in [(0x60, 1), (0x64, 5), (0x80, 2)]:
        address = 0x921000 + slot
        cpu.mem_write(TABLE + slot, words(address))
        cpu.mem_write(address, b'\xc2' + struct.pack('<H', argc * 4))
        cpu.hook_add(UC_HOOK_CODE, driver, begin=address, end=address)

    config = (run(0x456b10, 1, 2, 3, 4), run(0x456c60, 5, 6, 7, 8, 9), run(0x45c520))
    rows = list(cases())
    stream = io.BytesIO(native('--surfaces', rows))
    for case in rows:
        active, prior, op, pitch, stride, sx, dx, width = case
        cpu.mem_write(RECORD, words(1, 1, 0, 0, 0, 0, pitch, pitch, 9, 8, 1, OBJECT))
        cpu.mem_write(PIXELS, bytes([0xd3]) * (pitch * 9 * 4))
        if prior:
            assert run(0x456c10, RECORD, prior) == 1
        cpu.mem_write(RECORD, words(active))
        if op == 5:
            result = run(0x456c30, RECORD)
        elif op == 6:
            result = run(0x456b70, INPUT, stride, sx, 1, width, 6, RECORD, dx, 2)
        elif op == 7:
            result = run(0x456bb0, RECORD)
        else:
            result = run(0x456c10, RECORD, op)
        state = list(read(RECORD, 7))
        state[4:6] = [int(p == PIXELS) for p in state[4:6]]
        observed = struct.unpack('<11I', stream.read(44))
        assert observed == (*config, result, *state), (case, observed, state)
        # Windows clear writes a DWORD per logical pixel. Compare each
        # logical cell with the RAM backend's byte and check all four lanes.
        cells = pitch * 9
        pixels = cpu.mem_read(PIXELS, cells * (4 if op == 7 else 1))
        actual = stream.read(cells)
        if op == 7:
            actual = bytes(value for value in actual for _ in range(4))
        assert actual == pixels, case
    assert not stream.read()
    print(len(rows), 'Windows surface states and pixel buffers matched')


if __name__ == '__main__':
    main()
