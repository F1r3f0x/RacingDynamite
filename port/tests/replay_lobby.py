"""Compare host and client menu exchanges with the Windows lobby and transition."""
from itertools import product
from pathlib import Path
import struct
import subprocess
import sys

from replay_session import (BINARY, ROOT, STACK, UC_HOOK_CODE, UC_X86_REG_ESP, UC_X86_REG_EAX,
                            Uc, UC_ARCH_X86, UC_MODE_32, call, words)
from replay_settings import reference, pefile, load_target
sys.path.insert(0, str(ROOT / 'tests'))
from network_menu.oracle import (LOBBY, SYNC, STATE, SETTINGS, PLAYERS, SLOT, CAR, TICKS,
                                 COUNT, FLAGS, SEND, RECEIVE, POLL, FORMAT)


def cases():
    hello = words(1, 1)
    player = words(7, 8, 2) + b'GUEST'.ljust(15, b'\0')
    for ticks, count in product((0, 4, 5, 6), (0, 1, 3, 7)):
        for packet in (b'', player) if count else (b'',):
            yield 0, 3, ticks, -1, 0, count, max(count-1, 0), packet
        for host in (-1, 0):
            yield 0, 4, ticks, host, 0, count, 0, hello if count else b''
        yield 1, 3, ticks, -1, 0, count, 0, b''
    for n in range(2, 9):
        names = b''.join(f'RACER{i}'.encode().ljust(15, b'\0') for i in range(8))
        packet = words(6, n % 7, n % 4, n % 2, 1, n, n-1, *([2]*8),
                       *range(3, 11), *reversed(range(8))) + names
        for car in range(n):
            for data in (packet, words(8), b''):
                yield 1, 4, 0, 0, car, 1, 0, data


def main(binary):
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x11000)
    image = reference(pe)
    struct.pack_into('<I', image, 0x153, 6)
    for i in range(8):
        image[108+i*15:123+i*15] = (b'ABCDEFGHIJKLMN' if not i else f'CAR{i}'.encode()).ljust(15, b'\0')

    def hook(machine, address, size, _):
        sp = machine.reg_read(UC_X86_REG_ESP)
        a, b, c, d = struct.unpack('<4I', machine.mem_read(sp+4, 16))
        if address == POLL:
            trace.extend(b'P')
        elif address == SEND:
            trace.extend(b'S' + bytes((a & 255, c)) + machine.mem_read(b, c))
        elif address == FORMAT:
            name = bytes(machine.mem_read(c, 15)).split(b'\0')[0]
            machine.mem_write(a, name+b'\0')
        elif address == RECEIVE:
            trace.extend(b'R' + (b'\xff' if d else machine.mem_read(a, 1)))
            if packet:
                machine.mem_write(a, words(sender))
                machine.mem_write(b, packet)
                machine.mem_write(c, words(len(packet)))
            machine.reg_write(UC_X86_REG_EAX, int(bool(packet)))

    for pc in (POLL, SEND, FORMAT, RECEIVE):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, hook, begin=pc, end=pc)
    inputs, expected = bytearray(), bytearray()
    for index, case in enumerate(cases()):
        sync, mode, ticks, host, car, count, sender, packet = case
        inputs.extend((' '.join(map(str, (*case[:-1], len(packet))))+'\n').encode()+image+packet)
        trace = bytearray()
        cpu.mem_write(STACK-2048, bytes(2048))
        cpu.mem_write(STATE, words(mode, 0, sync, 0))
        cpu.mem_write(SETTINGS, bytes(image))
        for address, value in ((PLAYERS, 0), (COUNT, count), (TICKS, ticks), (CAR, car), (SLOT, host)):
            cpu.mem_write(address, words(value & 0xffffffff))
        cpu.mem_write(FLAGS, words(*(int(i % 3 != 1) for i in range(7))))
        call(cpu, SYNC if sync else LOBBY, words(STATE, SETTINGS))
        change = 0 if sync else cpu.reg_read(UC_X86_REG_EAX)
        result = [struct.unpack('<i', cpu.mem_read(addr, 4))[0]
                  for addr in (TICKS, SLOT, CAR, STATE+8, STATE+12, PLAYERS)]
        expected.extend(trace + ('E'+' '.join(map(str, [change, *result]))+'\n').encode())
        expected.extend(cpu.mem_read(SETTINGS, 1431))
    # Native bounds checks are separate from the Windows comparisons.
    # A rejected packet must leave the pending client and its roster intact.
    invalid = [(0, words(6)), (0, words(8) + bytes(1)), (1, words(8))]
    for offset, bad in ((1, 7), (2, 4), (3, 2), (4, 4), (5, 9), (6, 8),
                        (7, 3), (15, 11), (23, 8)):
        roster = bytearray(244)
        struct.pack_into('<7I', roster, 0, 6, 2, 1, 0, 1, 6, 1)
        struct.pack_into('<I', roster, offset*4, bad)
        invalid.append((0, roster))
    for sender, packet in invalid:
        inputs.extend(f'1 4 0 0 1 1 {sender} {len(packet)}\n'.encode()+image+packet)
        expected.extend(b'PR\x00E0 0 0 1 1 0 0\n'+image)
    got = subprocess.check_output([binary, '--lobby'], input=inputs)
    if got != expected:
        pos = next((i for i, pair in enumerate(zip(got, expected)) if pair[0] != pair[1]),
                   min(len(got), len(expected)))
        raise AssertionError((pos, got[pos:pos+30], expected[pos:pos+30]))
    print(f'Rejected {len(invalid)} invalid client messages. Paired engines exchanged race state, restarted and processed a client quit.')
    print(f'Matched {index+1} Windows lobby exchanges including packet bytes and packed settings.')


if __name__ == '__main__':
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else BINARY)
