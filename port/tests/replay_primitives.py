"""Compare built-in primitive descriptors and format 3 geometry to Windows."""
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from replay_lisa import (ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target,
                         machine, pefile, run, words)

BINARY = ROOT / 'port/build-san/rd_phase4_tests'
OUT, INPUT, HEAP = 0x980000, 0xa00000, 0x1000000


def compare(command, expected, data=b''):
    actual = subprocess.check_output([BINARY, command], input=data)
    assert len(actual) == len(expected), (command, len(actual), len(expected))
    if actual != expected:
        i = next(i for i, (x, y) in enumerate(zip(actual, expected)) if x != y)
        raise AssertionError((command, i, actual[i:i+16].hex(), expected[i:i+16].hex()))


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.mem_map(HEAP, 0x1000000)
    heap, live, names = HEAP, {}, []
    expected = bytearray()

    def read(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    def intercept(cpu, pc, size, user):
        nonlocal heap
        arg = read(cpu.reg_read(UC_X86_REG_ESP) + 4)
        if pc == 0x469400:
            assert arg and heap + arg <= HEAP + 0x1000000
            live[heap] = arg
            cpu.reg_write(UC_X86_REG_EAX, heap)
            heap += (arg + 7) & ~7
        elif pc == 0x4693b0:
            del live[arg]
        elif pc == 0x460c80:
            names.append(bytes(cpu.mem_read(arg, 64)).split(b'\0')[0] + b'\0')
            cpu.reg_write(UC_X86_REG_EAX, len(names))
        elif pc == 0x460150:
            mesh = read(arg + 56)
            vertices, faces = read(mesh), read(mesh + 12)
            expected.extend(words(vertices, faces))
            expected.extend(cpu.mem_read(read(mesh+4), vertices * 12))
            assert faces == len(names)
            for i, name in enumerate(names):
                expected.extend(cpu.mem_read(read(mesh+16) + i*16, 16))
                expected.extend(cpu.mem_read(read(mesh+20) + i*24, 24))
                expected.extend(name)
            names.clear()
            cpu.reg_write(UC_X86_REG_EAX, 1)

    # Replace CRT allocation and the material and scene registries only.
    for pc in (0x469400, 0x4693b0, 0x460c80, 0x460150, 0x4636b0):
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, intercept, begin=pc, end=pc)
    for size in (0, 1, 36, 65536):
        run(cpu, 0x45f4a0, size)
        ptr = cpu.reg_read(UC_X86_REG_EAX)
        assert bool(ptr) == bool(size) and live.get(ptr, 0) == size
        run(cpu, 0x45f8b0, ptr)
        assert not live
    for slot in (-1, *range(9)):
        for release in (0x460000, 0x460060):
            heap = HEAP
            cpu.mem_write(OUT, b'\xa5' * 60)
            run(cpu, 0x45fe30, OUT, slot)
            kind, p = read(OUT+52), read(OUT+56)
            assert not read(OUT) and not read(OUT+12) and read(OUT+16) == p
            expected.extend(words(read(OUT+4), read(OUT+8), kind))
            if kind == 1:
                count = read(p+12)
                expected.extend(words(read(p), count))
                assert not read(p+32)
                for i, offset in enumerate((4, 8, 16, 20, 24, 28)):
                    addr = read(p + offset)
                    assert addr == read(OUT + 20 + 4*i)
                    assert live.get(addr, 0) == count * (12, 8, 16, 16, 8, 4)[i]
                if count:
                    expected.extend(cpu.mem_read(read(p+16), 16*count))
                    expected.extend(cpu.mem_read(read(p+28), 4*count))
            elif kind == 2:
                expected.extend(cpu.mem_read(p, 16) + cpu.mem_read(p+20, 36))
                assert not read(p+56)
            elif kind == 3:
                expected.extend(cpu.mem_read(p, 20) + cpu.mem_read(p+28, 4))
                assert not read(p+32)
            elif kind == 4:
                expected.extend(cpu.mem_read(p, 41))
                assert not read(p+41)
            else:
                assert kind == 5 and not read(p+12) and not read(p+16) and not read(OUT+20)
                expected.extend(cpu.mem_read(p, 12))
            # Replace only the field released by the selected destructor.
            def allocate(offset):
                run(cpu, 0x45f4a0, 4)
                cpu.mem_write(offset, words(cpu.reg_read(UC_X86_REG_EAX)))
            allocate(OUT + (12 if release == 0x460000 else 0))
            if kind == 5:
                allocate(OUT+20 if release == 0x460000 else p+12)
            run(cpu, release, OUT)
            assert not live
    compare('--primitives', expected)
    print('Matched 20 Windows template and cleanup paths including all 100,000 triangle slots.')

    def instance(n):
        faces = (n + 2) // 3
        data = bytearray(words(n, faces))
        for i in range(n):
            data.extend(struct.pack('<iiiff', -i, 17*i, i+42, i/37, 1-i/79))
        for i in range(faces):
            data += words((3*i+2) % n, 3*i, (3*i+1) % n)
            data += b'ice\0' if i % 2 else b'asphalt1\0'
        return data

    data = words(5) + b''.join(instance(n) for n in (3, 49, 50, 4999, 5000))
    heap = HEAP
    expected.clear()
    cpu.mem_write(INPUT, data)
    run(cpu, 0x462110, OUT, INPUT, 0, 0, 0)
    assert not live and not names
    compare('--meshes', expected, data)
    compare('--meshes', b'', words(0))
    compare('--meshes', expected, words(6) + data[4:] + words(50000, 0))
    for bad in (data[:-1], words(1, 3, 2) + bytes(60) + words(3, 0, 1) + bytes(14),
                words(1, 1, 0) + bytes(12) + struct.pack('<ff', float('nan'), 1.0),
                words(1, 3, 67) + bytes(60+67*13)):
        assert subprocess.run([BINARY, '--meshes'], input=bad).returncode == 2
    print('Matched five Windows meshes across both capacity thresholds and rejected four malformed inputs.')


if __name__ == '__main__':
    main()
