"""Compare remote vehicle extrapolation and landing flags with Windows."""
from itertools import product
from pathlib import Path
import struct
import subprocess
import sys

from replay_lobby import (BINARY, ROOT, pefile, load_target, Uc, UC_ARCH_X86,
                          UC_MODE_32, words, call)


def main(binary):
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x11000)
    cpu.mem_map(0x760000, 0x30000)
    cpu.mem_write(0x5daffc, words(0x760000))
    cpu.mem_write(0x563d54, words(0x786000))
    rows, expected = [], bytearray()
    for i, gate, air, impact, height, speed in product(
            (0, 1, 5, 7), (0, 1, -1), (0, 1), (0, 3), (-10, 4.999, 5, 5.001, 31), (0, -8.5, 35.25)):
        r, p = 0x760000+i*0x484c, 0x786000+i*0x1d0
        pose = (123.125+i, -76.75, speed, -speed*.75)
        y, ground = height-20, -20
        rows.append(' '.join(map(str, (*pose, y, ground, air, impact, gate))))
        cpu.mem_write(p+0x68, struct.pack('<4d', *pose))
        cpu.mem_write(r+8, struct.pack('<d', y))
        cpu.mem_write(r+0x120, struct.pack('<d', ground))
        cpu.mem_write(r+0x270, words(air, 0, impact))
        cpu.mem_write(r+0x4848, struct.pack("<i", gate))
        call(cpu, 0x423f00, words(i))
        call(cpu, 0x423ea0, words(i))
        expected += cpu.mem_read(p+0x68, 16)+cpu.mem_read(r+0x270, 4)+cpu.mem_read(r+0x278, 4)
    actual = subprocess.check_output([binary, '--remote'], input='\n'.join(rows).encode())
    assert len(actual) == len(expected)
    for i, row in enumerate(rows):
        span = slice(i*24, (i+1)*24)
        assert actual[span] == expected[span], (row, actual[span], expected[span])
    print(f'Matched {len(rows)} Windows remote motion and landing cases.')


if __name__ == '__main__':
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else BINARY)
