"""Compare the Linux color adapters with whole tables produced by IGN_WIN.EXE."""
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from replay_road import ROOT, STACK, STOP, load_target, pefile

PALETTE, TARGET, TABLE = 0x920000, 0x921000, 0x930000


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x40000)
    palette = (ROOT/'build/port-assets/data/BALTAZAR/DATA/MENU.COL').read_bytes()[8:]
    target = bytes(reversed(palette))
    assert len(palette) == 768
    cpu.mem_write(PALETTE, palette)
    cpu.mem_write(TARGET, target)
    actual = subprocess.check_output([ROOT/'port/build-san/rd_phase5_tests', '--color'],
                                     input=palette+target)
    cursor = 0

    def compare(addr, length, *args):
        nonlocal cursor
        cpu.mem_write(STACK, struct.pack('<I' + 'i'*len(args), STOP, *args))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(addr, STOP, count=600_000_000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP, hex(addr)
        expected = (cpu.mem_read(TABLE, length) if length != 4 else
                    struct.pack('<I', cpu.reg_read(UC_X86_REG_EAX)))
        for i, (win, linux) in enumerate(zip(expected, actual[cursor:cursor+length], strict=True)):
            assert win == linux, (hex(addr), args, i, win, linux)
        cursor += length

    compare(0x402940, 65536, TABLE)
    compare(0x402450, 65536, PALETTE, TABLE, 128)
    for entry in (0x402320, 0x4023b0):
        compare(entry, 16*19, PALETTE, 16, TARGET, 19, TABLE, PALETTE, 0)
    for factor in (-1, 0, 1, 12, 127, 128, 255, 256, 301):
        compare(0x446480, 768, PALETTE, TARGET, TABLE, factor)
        compare(0x4464f0, 768, PALETTE, TARGET, TABLE, factor)
    for divisor in (256, 8192, 32768, 65536, 65537):
        compare(0x4022b0, 4, 0, 320, divisor)
    assert cursor == len(actual)
    print(f'Matched {cursor} bytes of transparency, blend, shading, palette and scanline results')


if __name__ == '__main__':
    main()
