"""Compare bolt contacts to Race_QueryGroundSurface with the original static mesh."""
import struct
import subprocess

from replay_lightning import BINARY, ROOT, STACK, STOP, RACERS, pefile, load_target
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x100000)

    def write(address, *values):
        cpu.mem_write(address, struct.pack('<' + 'I' * len(values), *(v & 0xffffffff for v in values)))

    camera, objects, bolt, result = 0x920000, 0x921000, 0x922000, 0x4c5498
    write(0x63c5f0, camera)
    write(0x63c5cc, objects)
    write(0x5285c0, 0)
    write(0x5daffc, RACERS)
    write(camera + 0x60, 1)
    write(objects, bolt)
    write(bolt, bolt, 0x493cf0, 0, 25600, 25, 25600)
    write(bolt + 30, 301)
    cases = [(x, 0, z, 0) for x in range(-20, 260, 5) for z in range(-65, 260, 5)]
    cases += [(x, 0, z, 0) for x in range(-16, 23) for z in range(-10, 13)]
    cases += [(0, y, 0, prior) for y in (-190, -189, 0, 189, 190) for prior in (-1, 349, 350, 0)]
    data = '\n'.join(' '.join(map(str, c)) for c in cases)
    rows = subprocess.check_output([BINARY, '0', '--strikes'], input=data, text=True).splitlines()
    hits = 0
    for case, row in zip(cases, rows, strict=True):
        x, y, z, prior = case
        write(result, prior)
        write(STACK, STOP, x + 25600, y + 25, z + 25600, -1, 50)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x427dc0, STOP, count=100000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        packet = struct.unpack('<13i', cpu.mem_read(result, 52))
        expected = [packet[0]]
        if packet[0] == 301:
            hits += 1
            expected.extend(packet[4:])
        assert list(map(int, row.split())) == expected, (case, row, expected)
    assert 0 < hits < len(cases)
    print(len(cases), 'Windows lightning probes matched including', hits, 'hits')


if __name__ == '__main__':
    main()
