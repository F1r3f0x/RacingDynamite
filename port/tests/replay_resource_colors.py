"""Compare whole Windows resource cubes, square spans, nearest matches and pitched RGB565 rows."""
from itertools import product
import subprocess

from replay_lisa import (ROOT, STACK, STOP, UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                         load_target, machine, pefile, run, words)

PALETTE, TARGET, OUTPUT = 0xb00000, 0xb01000, 0xb80000
CENTER = 0x51b360


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    expected = bytearray()
    run(cpu, 0x463b70)
    assert cpu.mem_read(0x4bacec, 4) == words(CENTER)
    first = CENTER - 299 * 4
    expected.extend(cpu.mem_read(first, 599 * 4))
    cpu.mem_write(first, words(47))
    run(cpu, 0x463b70)
    expected.extend(cpu.mem_read(first, 599 * 4))
    palettes = [(ROOT / 'build/port-assets/data/BALTAZAR/DATA/MENU.COL').read_bytes()[8:],
                bytes(range(256)) * 3, bytes([127, 128, 127, 129, 128, 127]) * 128]
    for palette in palettes:
        assert len(palette) == 768
        cpu.mem_write(PALETTE, palette)
        cpu.mem_write(OUTPUT, bytes([0xa5]) * 32770)
        cpu.mem_write(STACK, words(STOP, PALETTE, OUTPUT + 1))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        # Each cube scans 8,388,608 palette entries. Avoid a per-instruction hook.
        cpu.emu_start(0x463b00, STOP, timeout=30_000_000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        expected.extend(cpu.mem_read(OUTPUT, 32770))
        for j in range(256):
            cpu.mem_write(TARGET, words(j, 255-j, j ^ 0x55))
            run(cpu, 0x463bc0, TARGET, PALETTE, OUTPUT)
            expected.append(cpu.reg_read(UC_X86_REG_EAX))
    # Every possible packed value, plus discarded low bits and row padding.
    pixels = bytearray([0xcc])
    for row in range(256):
        for col in range(256):
            pixels.extend((row, ((row << 5) & 255) | (col >> 3), ((col << 3) & 255) | (row & 7)))
        pixels.extend(b'pad')
    pixels.append(0xcc)
    cpu.mem_write(PALETTE, bytes(pixels))
    blank = bytes([0xa5]) * (256 * 515 + 2)
    for width, src, dst in product((256, 17, 0, -1), (771, -771, 0), (515, -515, 0)):
        cpu.mem_write(OUTPUT, blank)
        run(cpu, 0x463c60, PALETTE + 1 + max(0, -255*src), width, 256, src,
            OUTPUT + 1 + max(0, -255*dst), dst)
        expected.extend(cpu.mem_read(OUTPUT, len(blank)))
    binary = ROOT / 'port/build-san/rd_phase5_tests'
    actual = subprocess.check_output([binary, '--resource-colors'], input=b''.join(palettes) + pixels)
    assert len(actual) == len(expected)
    if actual != expected:
        i = next(i for i, (a, b) in enumerate(zip(actual, expected)) if a != b)
        raise AssertionError((i, actual[i], expected[i]))
    print('Matched both square spans, 3 full Windows cubes, 768 searches and 36 RGB565 layouts.')


if __name__ == '__main__':
    main()
