"""Compare Windows shade blits with native-width C, including aliases."""
from itertools import product
import struct
import subprocess
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP
from replay_road import ROOT, STACK, STOP, pefile, load_target

BINARY = ROOT / 'port/build-san/rd_scene_tests'
BUFFER = 0x920000


def cases():
    yield 0, 0, 0, 256, 256, 65536, 0, 0, 131072, 256, 256
    for width, height in [(0, 1), (1, 0), (-1, 1), (1, -1), (1, 1)]:
        yield 0, 0, 0, width, height, 65536, 0, 0, 131072, 0, 0
    for pitch, stride in product((-9, 0, 3, 13), (-11, 0, 4, 17)):
        yield 30000, -2, -1, 4, 3, 66000, 3, 2, 131072, pitch, stride
    # Destination overlaps source in both directions, or overwrites lookup bytes.
    for dst in (65535, 65537):
        yield 65536, 0, 0, 40, 5, dst, 0, 0, 131072, 40, 40
    yield 256, 0, 0, 40, 5, 131072 + 256, 0, 0, 131072, 40, 40
    yield 0, 0, 2, 3, 3, 65536, 3, 2, 131072, -2147483648, -2147483648


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x100000)
    memory = (bytes(i >> 8 for i in range(65536)) + bytes(range(256)) * 256 +
              bytes(((i >> 8)*7 + i*3 + 11) & 255 for i in range(65536)))
    data = '\n'.join(' '.join(map(str, row)) for row in cases())
    native = subprocess.check_output([BINARY, '--shade'], input=data.encode())
    size = len(memory)
    for i, case in enumerate(cases()):
        args = list(case)
        for slot in (0, 5, 8):
            args[slot] += BUFFER
        cpu.mem_write(BUFFER, memory)
        if case[5] == 131072 + 256:
            cpu.mem_write(BUFFER + case[5], bytes([201, *range(199)]))
        cpu.mem_write(STACK, struct.pack('<12i', STOP, *args))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x446240, STOP, count=2_000_000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        assert cpu.mem_read(BUFFER, size) == native[i*size:(i+1)*size], case
    assert len(native) == (i+1)*size
    print(i+1, 'Windows shade blits matched including all 65,536 index pairs')


if __name__ == '__main__':
    main()
