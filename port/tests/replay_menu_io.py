"""Compare menu display, presentation and audio calls with the Windows executable."""
from itertools import product
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EAX
from replay_packing import machine, BINARY
from replay_sprites import words

CAMERA, FRAME, BLACK, BACK = 0x920000, 0x930000, 0x940000, 0x50e688
MIX, PALETTE, CLEAR, PRESENT, REBUILD, COPY, INIT, BANK, VOLUME = range(9)
CALLS = (0x457890, 0x456c40, 0x456bb0, 0x456c90, 0x456be0, 0x456b70, 0x4577a0, 0x459140, 0x457ae0)


def signed(value):
    return value - (1 << 32) if value >= 1 << 31 else value


def main():
    cpu, run, read, _ = machine()
    events = []

    def service(vm, address, size, data):
        op = CALLS.index(address)
        args = read(vm.reg_read(UC_X86_REG_ESP) + 4, 9)
        a = b = 0
        result = 1
        if op == MIX:
            result = mix
        elif op == PALETTE:
            assert args[0] == BLACK
        elif op in (CLEAR, PRESENT):
            assert args[0] == BACK
        elif op == REBUILD:
            a, b = read(0x4ba6e0, 2)
        elif op == COPY:
            a, b = args[4:6]
            assert args == (FRAME, a, 0, 0, a, b, BACK, 0, 0)
        elif op == INIT:
            assert args[0] == 0x4be808
            result = init
        elif op == BANK:
            assert bytes(vm.mem_read(args[0], 32)).split(b'\0')[0] == b'baltazar\\data\\sound\\'
            a = args[1]
        elif op == VOLUME:
            a = args[0]
        events.extend((op, a, b))
        vm.reg_write(UC_X86_REG_EAX, result & 0xffffffff)

    for entry in CALLS:
        cpu.mem_write(entry, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=entry, end=entry)
    cases = list(product(range(3), (0, 1), (0, 1, -1), (0, 1, -1), (0, 1), (0, 1, -7)))
    data = ''.join(' '.join(map(str, case)) + '\n' for case in cases)
    out = subprocess.check_output([BINARY.with_name('rd_audio_tests'), '--menu-io'], text=True, input=data)
    for case, row in zip(cases, out.splitlines(), strict=True):
        mode, skip, enabled, preview, init, mix = case
        for cell, value in ((0x4be730, mode), (0x4be65c, skip), (0x4be874, enabled),
                            (0x4c50f4, preview), (0x4be818, CAMERA), (0x4be840, FRAME),
                            (0x4beb38, BLACK), (0x4be5f0, -1), (0x4be590, -1)):
            cpu.mem_write(cell, words(value))
        cpu.mem_write(CAMERA, bytes(256))
        cpu.mem_write(0x4be808, bytes(12))
        events.clear()
        run(0x403b10)
        run(0x403da0)
        update, poll = signed(run(0x403e70)), signed(run(0x411630))
        run(0x403bc0)
        zoom, = struct.unpack('<d', cpu.mem_read(CAMERA + 48, 8))
        expected = [*events, update, poll, read(0x4be65c)[0], *read(0x4ba6e0, 4),
                    read(CAMERA + 0x9c)[0], zoom, *read(0x4be808, 3),
                    read(0x4be5f0)[0], read(0x4be874)[0], signed(read(0x4be590)[0])]
        assert list(map(int, row.split())) == expected, (case, row, expected)
    print('Matched', len(cases), 'Windows menu display and audio sequences')


if __name__ == '__main__':
    main()
