"""Compare the Linux slot merge with the Windows callback and player poll."""
import struct
import subprocess
import sys

from replay_lobby import (BINARY, ROOT, UC_HOOK_CODE, UC_X86_REG_EAX, Uc, UC_ARCH_X86,
                          UC_MODE_32, call, words, pefile, load_target)
from network_menu.oracle import (SESSION, COUNT, IDS, FLAGS, ENUM_N, ENUM_IDS, ENUM_FLAGS,
                                 ENUM_DATA, OBJECT, TABLE, ENUM, CAPS, DETAILS, POLL)

CALLBACK = 0x45acd0
NAME = OBJECT+0x600


def main(binary):
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x11000)
    cpu.mem_map(OBJECT, 4096)
    for address, value in ((SESSION, OBJECT), (OBJECT, TABLE), (TABLE+48, ENUM),
                           (TABLE+56, CAPS), (TABLE+76, DETAILS), (NAME+8, NAME+16)):
        cpu.mem_write(address, words(value))

    def read(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    def provider(machine, address, size, _):
        if address == ENUM:
            for addr, data in snapshot:
                machine.mem_write(addr, data)
        machine.reg_write(UC_X86_REG_EAX, 0)

    for addr, argc in ((ENUM, 5), (CAPS, 3), (DETAILS, 4)):
        cpu.mem_write(addr, b'\xc2'+struct.pack('<H', 4*argc))
        cpu.hook_add(UC_HOOK_CODE, provider, begin=addr, end=addr)
    rows, expected = [], []
    for mask in range(128):
        initial = [100+i for i in range(7) if mask & (1 << i)]
        for reset, ids in enumerate((initial, initial[::-2], list(range(100, 107)), [], [103, 103])):
            if not reset:
                cpu.mem_write(COUNT, words(0))
                cpu.mem_write(IDS, bytes(92))
                cpu.mem_write(FLAGS, bytes(92))
            rows.append(' '.join(map(str, (int(not reset), len(ids), *ids))))
            cpu.mem_write(ENUM_N, words(0))
            for player in ids:
                call(cpu, CALLBACK, words(player, 0, NAME, 0, 0))
                assert cpu.reg_read(UC_X86_REG_EAX) == 1
            snapshot = [(a, bytes(cpu.mem_read(a, n))) for a, n in (
                (ENUM_N, 4), (ENUM_IDS, len(ids)*4), (ENUM_FLAGS, len(ids)*4),
                (ENUM_DATA, len(ids)*100)) if n]
            call(cpu, POLL)
            assert cpu.reg_read(UC_X86_REG_EAX) == 1
            values = [read(ENUM_N), read(COUNT)]
            for n, a, b in ((values[0], ENUM_IDS, ENUM_FLAGS), (values[1], IDS, FLAGS)):
                for i in range(n):
                    values.extend((read(a+4*i), read(b+4*i)))
            expected.append(values)
    lines = subprocess.check_output([binary, '--roster'], input='\n'.join(rows)+'\n', text=True)
    for case, line, want in zip(rows, lines.splitlines(), expected, strict=True):
        assert list(map(int, line.split())) == want, (case, line, want)
    print(f'Matched {len(rows)} Windows player polls. Checked seven simultaneous TCP clients.')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else BINARY)
