"""Compare menu request fields and disabled playback with IGN_WIN.EXE."""
from itertools import product
import struct
import subprocess

from replay_road import (ROOT, STACK, STOP, load_target, pefile, Uc, UC_ARCH_X86, UC_MODE_32,
                         UC_HOOK_CODE, UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX)

PLAY, SUBMIT, ENABLED = 0x403d40, 0x4579b0, 0x4be874


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x20000)
    request = []

    def submit(machine, addr, size, data):
        ptr, = struct.unpack('<I', machine.mem_read(machine.reg_read(UC_X86_REG_ESP) + 4, 4))
        request.extend(struct.unpack('<8i', machine.mem_read(ptr, 32)))
        machine.reg_write(UC_X86_REG_EAX, 0x123456)

    cpu.mem_write(SUBMIT, b'\xc3')
    cpu.hook_add(UC_HOOK_CODE, submit, begin=SUBMIT, end=SUBMIT)
    lines, expected = [], []
    for args in product((0, 1, -1), (0, 127), (-1, 0, 1, 2, 3, 15), (0, 65000, 65536), (0, 22000, 22050)):
        request.clear()
        cpu.mem_write(ENABLED, struct.pack('<i', args[0]))
        cpu.mem_write(STACK, struct.pack('<I4i', STOP, *args[1:]))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(PLAY, STOP, count=200)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        value = cpu.reg_read(UC_X86_REG_EAX)
        expected.append([*request, -1 if value == 0xffffffff else value])
        lines.append(' '.join(map(str, args)))
    out = subprocess.check_output([ROOT/'port/build-san/rd_audio_tests', '--menu-audio'],
                                  input='\n'.join(lines), text=True)
    for case, want, row in zip(lines, expected, out.splitlines(), strict=True):
        assert list(map(int, row.split())) == want, (case, want, row)
    print(f'Matched {len(lines)} Windows menu audio calls including disabled playback.')


if __name__ == '__main__':
    main()
