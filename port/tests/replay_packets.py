"""Compare complete race exchanges, including both event dispatches, to Windows."""
from collections import deque
from itertools import product
import random
import struct
import subprocess
import sys

from replay_lobby import (BINARY, ROOT, STACK, UC_HOOK_CODE, UC_X86_REG_ESP, UC_X86_REG_EAX,
                          Uc, UC_ARCH_X86, UC_MODE_32, call, words, pefile, load_target)
from race_packets.oracle import (TX, RX, SEND, RECEIVE, COUNT, ACTIVE, STATE, EVENT, QUIT,
                                 OUTPUT, PLAYERS, HOST, SELECT, RACERS, CAMERAS, STRIDE, VIEW)
from host_events.host_events_contract import (ENTRY, NOTIFY, FORMAT, FLAGS, HOST_QUIT,
                                               HOST_RESTART, PLAYER_SLOT, RACER_SLOT, LANGUAGE)

NAMES = 0x741000


def cases():
    for mode, n, peers, language in product((3, 4), (2, 6, 8), (1, 3, 7), range(6)):
        for event in (0, 3, 100, 101, 102):
            yield mode, peers, n-1, n, event, int(mode == 3), language


def main(binary):
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x11000)
    cpu.mem_map(RACERS, 0x42000)
    for i in range(8):
        cpu.mem_write(NAMES+76*i+60, b'GUEST\0')

    def string(address):
        return bytes(cpu.mem_read(address, 80)).split(b'\0')[0]

    def hook(machine, address, size, _):
        sp = machine.reg_read(UC_X86_REG_ESP)
        a, b, c, d = struct.unpack('<4I', machine.mem_read(sp+4, 16))
        if address == SEND:
            assert c == 198
            trace.extend(b'S'+bytes([a])+machine.mem_read(b, c))
        elif address == RECEIVE:
            assert machine.mem_read(c, 4) == words(1024) and not d
            trace.extend(b'R'+machine.mem_read(a, 1))
            machine.reg_write(UC_X86_REG_EAX, int(bool(queue)))
            if queue:
                machine.mem_write(b, queue.popleft())
                machine.mem_write(c, words(198))
        elif address == FORMAT:
            machine.mem_write(a, string(b) % string(c)+b'\0')
        else:
            assert (b, c, d) == (80, 8, 0xffffffff)
            trace.extend(b'N'+string(a)+b'\n')

    for pc in (SEND, RECEIVE, NOTIFY, FORMAT):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, hook, begin=pc, end=pc)
    rng = random.Random(717)
    source, expected = bytearray(), bytearray()
    for i, case in enumerate(cases()):
        mode, peers, selected, n, event, quitter, language = case
        cars, bodies = rng.randbytes(n*STRIDE), rng.randbytes(n*VIEW)
        queue = deque()
        for j, player in enumerate((n+1, selected, 0, 1, 1)):
            code = (0, 102, 100, 101, 102, 3)[language] if j >= 3 else 0
            queue.append(struct.pack('<IHHHH', 5, player, (0, 10, 65535)[j % 3], code, 1)
                         + rng.randbytes(186))
        source.extend((' '.join(map(str, (*case, len(queue))))+'\n').encode())
        source.extend(cars+bodies+b''.join(queue))
        trace = bytearray()
        cpu.mem_write(RACERS, cars)
        cpu.mem_write(CAMERAS, bodies)
        cpu.mem_write(ACTIVE, words(*(int(k % 3 != 1) for k in range(7))))
        cpu.mem_write(OUTPUT, bytes(198))
        cpu.mem_write(FLAGS, bytes(32))
        for address, value in ((STATE, mode), (COUNT, peers), (PLAYERS, n), (HOST, 0),
                               (SELECT, selected), (EVENT, event), (QUIT, quitter),
                               (PLAYER_SLOT, NAMES), (RACER_SLOT, RACERS), (LANGUAGE, language),
                               (HOST_QUIT, 0), (HOST_RESTART, 0)):
            cpu.mem_write(address, words(value))
        args = words(STATE, RACERS, CAMERAS)
        call(cpu, ENTRY)
        call(cpu, TX, args)
        call(cpu, RX, args+struct.pack('<d', 19.75))
        call(cpu, ENTRY)
        expected.extend(trace)
        for addr in (EVENT, QUIT, HOST_QUIT, HOST_RESTART):
            expected.extend(cpu.mem_read(addr, 4))
        expected.extend(cpu.mem_read(FLAGS, 32))
        expected.extend(cpu.mem_read(RACERS, len(cars)))
        expected.extend(cpu.mem_read(CAMERAS, len(bodies)))
        if i % 12 == 11:
            actual = subprocess.check_output([binary, '--packets'], input=source)
            if actual != expected:
                offset = next(k for k, pair in enumerate(zip(actual, expected, strict=True)) if pair[0] != pair[1])
                raise AssertionError((i, offset, actual[offset:offset+24], expected[offset:offset+24]))
            source.clear()
            expected.clear()
    assert not source
    print(f'Matched {i+1} Windows exchanges including racer records, packets and localized notices.')


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else BINARY)
