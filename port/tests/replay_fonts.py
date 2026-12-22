"""Compare native LFT lifecycle, complete slots and sprite calls against Windows."""
import struct
import subprocess
import sys
from unicorn import UC_HOOK_CODE
from replay_lisa import ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target, machine, pefile, run, words

TABLE, ERROR, READY, BUFFER = 0x63f2e0, 0x4bab34, 0x4ba6c4, 0xb00000
INIT, SHUTDOWN, LOAD, UNLOAD = 0x456180, 0x456210, 0x456420, 0x456470
READ, FREE, HANDLE = 0x4574a0, 0x45b000, 0x456d40


def startup(binary):
    from replay_lisa import STOP
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cases = [(fail, start) for fail in range(-1, 11) for start in range(30)]
    data = ''.join(f'{fail} {start}\n' for fail, start in cases)
    output = subprocess.check_output([binary, '--system-assets'], input=data.encode())
    lines = iter(output[65536:].decode().splitlines())
    descriptors, paths = [], []

    def service(cpu, pc, size, opaque):
        sp = cpu.reg_read(UC_X86_REG_ESP)
        a, b = struct.unpack('<2I', cpu.mem_read(sp + 4, 8))
        result = 1
        if pc in (READ, LOAD):
            n = len(paths)
            paths.append(bytes(cpu.mem_read(a, 64)).split(b'\0')[0].decode())
            if pc == READ:
                result = 0 if n == fail else BUFFER + n * 0x20000
            else:
                assert b == 0
                result = 0xffffffff if n == fail else (start + (n-3)*7) % 30
        elif pc == HANDLE:
            w, h, _, pixels, stride, x, y = struct.unpack('<7I', cpu.mem_read(a + 4, 28))
            descriptors.append((w, h, pixels - BUFFER, stride, x, y))
        elif pc == 0x4695c0:
            # Startup's sprintf copies the constant palette filename.
            cpu.mem_write(a, bytes(cpu.mem_read(b, 8)))
            result = 7
        cpu.reg_write(UC_X86_REG_EAX, result)

    for pc in (READ, LOAD, HANDLE, 0x45ad80, 0x456be0, 0x456c40, 0x456cc0, 0x45b550, 0x45b5c0, 0x4695c0):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
    fail, start = -1, 0
    run(cpu, 0x417ea0, stop=0x401000)
    assert output[:65536] == cpu.mem_read(0x620000, 65536)
    assert len(descriptors) == 5
    for desc in descriptors:
        assert tuple(map(int, next(lines).split())) == desc
    for fail, start in cases:
        paths.clear()
        cpu.mem_write(0x552fd0, bytes(32))
        cpu.mem_write(TABLE, bytes(30 * 1600))
        run(cpu, 0x418130, stop=STOP if fail < 0 else 0x4697e0)
        status = 1
        if fail >= 0:
            code, = struct.unpack('<i', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP) + 4, 4))
            assert code == (1 if fail < 3 else -1)
            status = 0 if fail < 3 else 2 - fail
        fields = [v for slot in range(30)
                  for v in struct.unpack('<2i', cpu.mem_read(TABLE + 1600 * slot + 12, 8))]
        ids = struct.unpack('<8i', cpu.mem_read(0x552fd0, 32))
        expected = [*paths, str(status), *map(str, ids), *map(str, fields)]
        actual = next(lines).split()
        assert actual == expected, (fail, start, expected, actual)
    assert not list(lines)
    print(f'Matched the Windows color lookup, five system sprites and {len(cases)} startup sequences.')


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
    startup(binary)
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
