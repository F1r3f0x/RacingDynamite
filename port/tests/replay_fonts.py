"""Compare native LFT lifecycle, complete slots and sprite calls against Windows."""
import struct
import subprocess
import sys
from unicorn import UC_HOOK_CODE
from replay_lisa import ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target, machine, pefile, run, words

TABLE, ERROR, READY, BUFFER = 0x63f2e0, 0x4bab34, 0x4ba6c4, 0xb00000
INIT, SHUTDOWN, LOAD, UNLOAD = 0x456180, 0x456210, 0x456420, 0x456470
READ, FREE, HANDLE = 0x4574a0, 0x45b000, 0x456d40


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    serial = 0
    events = bytearray()
    commands = bytearray()
    checks = []

    def service(cpu, pc, size, user):
        nonlocal serial
        sp = cpu.reg_read(UC_X86_REG_ESP)
        first, second = struct.unpack('<II', cpu.mem_read(sp+4, 8))
        result = 1
        if pc == READ:
            result = BUFFER if data else 0
        elif pc == FREE:
            assert second == BUFFER
        elif pc == HANDLE:
            if first:
                w, h, flags, pixels, stride, x, y = struct.unpack('<7I', cpu.mem_read(first+4, 28))
                assert flags == x == y == second == 0
                serial += 1
                result = serial
                events.extend(words(result, w, h, stride, pixels-BUFFER))
            else:
                events.extend(words(second))
        cpu.reg_write(UC_X86_REG_EAX, result)

    for pc in (READ, FREE, HANDLE, 0x45b1b0, 0x45b360, 0x45b410):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)

    fonts = sorted((ROOT / 'build/port-assets/data').rglob('*.LFT'))
    assert len(fonts) == 19
    files = [path.read_bytes() for path in fonts]
    sample = files[0]
    steps = [(SHUTDOWN, 0), (LOAD, b''), (LOAD, sample), (INIT, 0),
             (LOAD, b'BAD!' + sample[4:]), (LOAD, sample[:4]+b'xx'+sample[6:])]
    steps += [(LOAD, f) for f in files[1:]]
    steps += [(UNLOAD, 3), (LOAD, files[-1])] + [(LOAD, sample)]*12
    steps += [(SHUTDOWN, 0), (INIT, 0), (LOAD, files[1]), (SHUTDOWN, 0)]
    for op, arg in steps:
        events.clear()
        data = arg if op == LOAD else b''
        if data:
            cpu.mem_write(BUFFER, data)
        commands.extend(words(op, len(data) if op == LOAD else arg) + data)
        run(cpu, op, 0x940000 if op == LOAD else arg, 0)
        state = words(cpu.reg_read(UC_X86_REG_EAX)) + cpu.mem_read(READY, 4) + cpu.mem_read(ERROR, 4)
        checks.append((op, events + state + cpu.mem_read(TABLE, 30*1600)))
    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_phase5_tests'
    output = subprocess.check_output([binary, '--fonts'], input=bytes(commands))
    offset = 0
    for i, (op, expected) in enumerate(checks):
        actual = output[offset:offset+len(expected)]
        if actual != expected:
            pos = next((j for j, (a, b) in enumerate(zip(actual, expected)) if a != b), len(actual))
            raise AssertionError((i, hex(op), pos, actual[pos:pos+12], expected[pos:pos+12]))
        offset += len(expected)
    assert offset == len(output)
    print(f'Matched {len(steps)} Windows lifecycle calls, {serial} glyph descriptors and all 30 slots.')


if __name__ == '__main__':
    main()
